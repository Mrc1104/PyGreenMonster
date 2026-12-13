'''
BeamModulation socket client
--replacement for VxWorks and BMWClient.C---
--- victoria owen ----
--- june 2019 ----
'''

import tkinter as tk
from tkinter import ttk
import GUI.utils as u
from ctypes import cdll
import time
from array import array
import signal
import sys
import Bindings.EpicsVar
import Bindings.BMW as bmw
import Bindings.RemexClient as Remex

print("Starting BMW")

#seq_coil1 = [1,2,3,4,5,6,7] #sequence for 1st channel/sinewave coil
#seq_coil2 = [0,0,0,0,0,0,0] #sequence for 2nd channel/rampfunc coil 

#SAFETY TEST
seq_amp1 = [ 600, 450, 450, 450, 450, 450, 450, 120] #crate amplitude [ramp, 1,2,3,4,5,6,7]
seq_amp2 = [0.60,0.45,0.45,0.45,0.45,0.45,0.45,0.12] #EPICS amplitude [ramp,1,2,3,4,5,6,7]


#seq_amp2 = [a/1000 for a in seq_amp1] #EPICS amplitudes
bmw_freq1= 10
bmw_freq2= bmw_freq1
bmw_max_period=100

cmsg = Remex.CMsgServer(Remex.RemexClientLib, bytes("adaqeb3.jlab.org", "utf-8"), bytes("MollerCH", "utf-8"))
remex = Remex.RemexClient(Remex.RemexClientLib, bytes("chROC", "utf-8"), cmsg);

# Coil List
hall_meta = bmw.ACTIVE_COILS_HALL[bmw.Hall.A]
bmw_obj     = []
for id, info in hall_meta.items():
    bmw_obj.append( bmw.Coil(id, info["name"], info["card"], info["chan"], info["hall"], info["modtype"], info["descr"]) )

modstate   = EpicIntVar("BEAMMODSWITCH")
gatestate  = EpicIntVar("HallA:CAsecure_status")
hall_a_ffb = EpicIntVar("FB_A:pause")
hall_c_ffb = EpicIntVar("FB_C:pause")

sleepseconds= 60 #time (in seconds) between supercylces

def Check_BMW_Alive():
    pass
#  packet = [u.COMMAND_BMW, BMW_RUN_IN_PROGRESS, 0, 0, 0, "Check for BMW alive", "Y"]
#  err_flag, reply = u.send_command(u.Crate_CH, packet)
#  if (int(reply[2]) == 1):
#    print("CODA alive")
#    return True
#  else:
#    print("CODA NOT alive")
#    return False




class bmwInitializeCoils():
  def BModEnabled():
    g_success, g_res = gatestate.GetVal()
    m_success, m_res = modstate.GetVal()
    return (g_success and g_res == 1) and (m_sucess and m_res ==1 )

#*****EPICS amplutide in Amps not uA, figure out how to send a packet with float (not integer) 
  def initializing():
    print("initializing all channels")

    while True:

      if ( BModEnabled()  and seq_amp2[7]<=0.220):
        print("all good. let's modulate")



        #
        flag = bmw.SetBMWValue(remex.GetClient(), BMW_COIL1_FREQ, bmw_freq1)
        flag = bmw.SetBMWValue(remex.GetClient(), BMW_COIL2_FREQ, bmw_freq2)
        flag = bmw.SetBMWValue(remex.GetClient(), BMW_PERIOD_MAX, bmw_max_period+2)

#INITIALIZE ALL 8 VME FUNCTION GEN CHANNELS   

#Loop through bmw_obj for for coil {0: ramp, 1-7: modulation}
        for i in bmw_obj:

#LEAVE THE TRIGGER STATE IN ORDER TO BEGIN CONFIG
#### or check cageFFB_waveState. if !=1 then leave_trigger, if =1 then proceed with configuration 
          def leave_trigger_state():
            flag = i.DisableTrig()
            print(f"{i.name} leaving trigger state to begin configuration of coil, status = {flag}")
          leave_trigger_state()

#AMPLITUDE
          def set_coil1_amp():
            flag = i.SetAmplitude(seq_amp2[i])
            flag, val = i.GetAmplitude()
            print(f"{i.name} amplitude set to {val}, status = {flag}")
          set_coil1_amp()

#FREQUENCY  
          def set_coil1_freq():
            flag = i.SetFrequency(bmw_freq1)
            flag, val = i.GetFrequency()
            print(f"{i.name} frequency set to {val}, status = {flag}")
          set_coil1_freq()


#PERIOD  
          def set_coil1_period(): 
            flag = i.SetCycles(bmw_max_period)
            flag, val = i.GetCycles()
            print(f"{i.name} cycles set to {val}, status = {flag}")
          set_coil1_period()


#SINEWAVE or RAMPWAVE
          def set_wavefunction():
            flag = i.SetDefaultWave()
            flag, val = i.CheckWave()
            print(f"{i.name} wave set to {val.name}, status = {flag}")
          set_wavefunction()

          time.sleep(2)
#######add a pause before entering trigger state? time.sleep(sleepseconds)????????########

  

#Countdown to make configuration puts easier to read####
          maxcountdown = 3
          for countdown in reversed(range(1,maxcountdown+1)):
            print(maxcountdown)
          print("*******obj", i, "configured*********")
      #bmodobj_unset()? 

        break

      else:
        print("no good. modstate =", modstate, "gatestate=", gatestate," will check again soon, meanwhile !!Call MCC!! and check wiki-howto")
        time.sleep(10)
        continue

  def check_initialization():
    _, flag, val = bmw.GetBMWValue(remex.GetClient(), BMW_PERIOD_MAX)
    if (flag or val == bmw_max_period+2):
      print("Crate is initialized!")
    else:
      fbmod.initializing()



class bmwSuperLoop():
  bmwcycnum=0
  supercycle_max=0
  setcycle=3016

  def get_cycnum_from_file():
    cycfile = open("bmwcycnum_counter.txt", "r+")
    l = [cycfile.read()]
    strg= l[0]
    #    cyclelist = strg.split("\n")
    #    del cyclelist[-1]
    #    print(cyclelist)
    #    bmwcycnum = int(cyclelist[-1])
    bmod2.bmwcycnum = int(strg.split("\n")[-2])
    print(bmod2.bmwcycnum,"is cycle number")
    bmod2.supercycle_max = bmod2.bmwcycnum + bmod2.setcycle
    cycfile.close()

  def supercycle():
#    supercycle_max = 4 #maximum number of supercycles//sahould be a very very large limit 
#    bmwcycnum=0
    bmw_freq= bmw_freq1 #ln52; nominal 15Hz; 30Hz for 240Hz helicity fliprate
    helicity_freq=30
    bmw_phase_num = helicity_freq//bmw_freq #calculate phasenumber. flip_rate/frequency
    triglength = (bmw_max_period//bmw_freq)+3
    seq_sine = [3,2] #sequence for 1st channel/sinewave coil
    seq_ramp = [0,0] #sequence for 2nd channel/rampfunc coil    
#    seq_sine = [1,2,3,4,5,6] #sequence for 1st channel/sinewave coil, no energy modulation
#    seq_ramp = [0,0,0,0,0,0] #sequence for 2nd channel/rampfunc coil, no energy modulation
#    seq_sine = [1,2,3,4,5,6,7] #sequence for 1st channel/sinewave coil, with energy modulation
#    seq_ramp = [0,0,0,0,0,0,0] #sequence for 2nd channel/rampfunc coil, with energy modulation
    print("******SUPERCYCLE********")

    if (Check_BMW_Alive() and BModEnabled()):
      print("all good. let's modulate")

      cycfile = open("bmwcycnum_counter.txt", "w")
      bmod2.bmwcycnum= bmod2.bmwcycnum+1

      flag = bmw.SetBMWValue(remex.GetClient(), BMW_CYCLE_CNT, bmod2.bmwcycnum)
      cycfile.write(str(bmod2.bmwcycnum))
      cycfile.write("\n")
      cycfile.close()  

      def crate_pause_FFB():
        flag = bmw.SetBMWValue(remex.GetClient(), BMW_FFB_PAUSED, 1)
        print("*Here I tell the crate I'm  paussing FFB*")
      crate_pause_FFB()

      def pause_FFB():
        flagA = hall_a_ffb.SetVal(1) # pass Hall A ffb
        flagC = hall_c_ffb.SetVal(1) # pass Hall A ffb
        print(f"Hall A FFB Paused, status = {flagA} | Hall C FFB Paused, status = {flagC}")
      pause_FFB()

      ####  Loop through the coils in the squence
      for s,r in zip(seq_sine, seq_ramp):
        if (not  Check_BMW_Alive()):
          break
        coil1 = bmw_obj[s]
        coil2 = bmw_obj[r]
        ### set phase number helicity flip rate divided by sinewave frequency //bmw_phase_num
        def set_phase_number():
          flag = bmw.SetBMWValue(remex.GetClient(), BMW_PHASE_MAX, bmw_phase_num)
          print(f"Setting Phase Number to {bmw_phase_num}, status = {flag}")
        set_phase_number()
        
        def period_reset():
          flag = bmw.SetBMWValue(remex.GetClient(), BMW_PERIOD, 0)
          print(f"Setting Period Number to {0}, status = {flag}")
        period_reset()

        def bmw_obj_set():
          #              packet = [u.COMMAND_BMW, BMW_OBJ, s, 0, 0, "reset obj", "Y"]
          #              err_flag, reply = u.send_command(u.Crate_CH, packet)
          coil1.SetDefaultWave()
          #
          flag = bmw.SetBMWValue(remex.GetClient(), BMW_COIL1_ID, coil1.id)
          print(f"Setting Coil1 ID to {coil.id}, status = {flag}")
          #
          flag = bmw.SetBMWValue(remex.GetClient(), BMW_COIL1_AMP, seq_amp1[s])
          print(f"Setting Coil1 Amp to {seq_amp1[s]}, status = {flag}")
          time.sleep(2)

          flag = coil1.EnableTrig()
          print(f"Enabling trigger for Coil1 ({coil1.name}), status = {status}")
          time.sleep(3)

          coil2.SetDefaultWave()
          #
          flag = bmw.SetBMWValue(remex.GetClient(), BMW_COIL2_ID, coil2.id)
          print(f"Setting Coil2 ID to {coil2.id}, status = {flag}")
          #
          flag = bmw.SetBMWValue(remex.GetClient(), BMW_COIL2_AMP, seq_amp1[r])
          print(f"Setting Coil2 Amp to {seq_amp1[r]}, status = {flag}")
          time.sleep(2)


          flag = coil2.EnableTrig()
          print(f"Enabling trigger for Coil2 ({coil2.name}), status = {status}")
          time.sleep(3)

        bmw_obj_set()
        time.sleep(20)  ## Not sure if we need this...added this pause for CREX

        def sending_trigger():
          flag = bmw.SetBMWValue(remex.GetClient(), BMW_TRIG_ARMED, 1)
          print(f"Arming Crate Trigger, status = {flag}")
        sending_trigger()
        time.sleep(triglength)

        ####LEAVE THE TRIGGER STATE 
        def leave_trigger_state(coil):
          flag = coil.DisableTrig()
          print(f"Disabling trigger for {coil2.name}, status = {status}")
        time.sleep(5)
        leave_trigger_state(coil1)
        time.sleep(5)
        leave_trigger_state(coil2)

        def bmw_obj_reset():
          flag = bmw.SetBMWValue(remex.GetClient(), BMW_COIL1_ID, 0)
          print(f"Resetting Coil1 ID to {0}, status = {flag}")
          flag = bmw.SetBMWValue(remex.GetClient(), BMW_COIL2_ID, 0)
          print(f"Resetting Coil2 ID to {0}, status = {flag}")
        bmw_obj_reset()
        ###  End of the loop for modulating one coil+ramp at a time.

      def unpause_FFB():

        flagA = hall_a_ffb.SetVal(0) # pass Hall A ffb
        flagC = hall_c_ffb.SetVal(0) # pass Hall A ffb
        print(f"Hall A FFB Unpaused, status = {flagA} | Hall C FFB Unaused, status = {flagC}")
      unpause_FFB()

      def crate_unpause_FFB():
        flag = bmw.SetBMWValue(remex.GetClient(), BMW_FFB_PAUSED, 0)
        print(f"*Here I tell the crate I've turned FFB back on, I'm done modulatin......for now*, status = {flag}")
      crate_unpause_FFB()
      
      print("bmwcycnum =", bmod2.bmwcycnum, "complete")
      flag = bmw.SetBMWValue(remex.GetClient(), BMW_CYCLE_CNT, 0)
      print("Setting Cycle CNT to 0, status = {flag}")

      def long_pause_state():
        if (Check_BMW_Alive()):
          print("returned to physics running, no beam modulation.\n long pause before next cycle. coil configuration still loaded")
          time.sleep(sleepseconds)
        else:
          print("returned to physics running, no beam modulation.\n start looping to wait for CODA.  coil configuration still loaded")
          time.sleep(6)
      long_pause_state()

    else:
      print("no good. Check_BMW_Alive() = ",Check_BMW_Alive(),"modstate =", modstate, "gatestate=", gatestate,". Wavestates still loaded,  will check again soon, meanwhile: !!!Call MCC!!! and check wiki-howto")
      time.sleep(10)

  def ContinuousLoop(fbmod):
    fbmod.initializing()
    bmod2.get_cycnum_from_file()
    while bmod2.bmwcycnum < (bmod2.supercycle_max):
      print("Check if the crate is initialized.")
      fbmod.check_initialization()
      print("Try to run one supercycle.")
      bmod2.supercycle()


fbmod=bmwInitializeCoils
bmod2=bmwSuperLoop
bmod2.ContinuousLoop(fbmod)
