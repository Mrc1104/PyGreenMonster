from enum import IntEnum
import Bindings.BMW as bmw
class SuperCycleState(IntEnum):
    DISABLED = 0
    CONFIG   = 1
    PRIMED   = 2
    NOTREADY = 3
    RUNNING  = 4
    WAITING  = 5

class SingleSetVar:
   def __init__(self):
       self._val = None
       self._set = False
   def SetVal(self, val):
       if self._set:
           raise RuntimeError("SingleSetVar::SetVal: Already Set")
       self._val = val
   def GetVal(self):
       return self._val
   def SetFlag(self):
       self._set = True
   def GetFlag(self) ->bool:
       return self._set
   def SetAndLock(self, val):
       self.SetVal(val)
       self.SetFlag()
   def Reset(self):
       self._val = None
       self._set = False


# Trig is only set if Amp is set
# Amp is only set if trig is unset
# Default state is both unset
class CoilSetVars:
    def __init__(self):
        self.amp_set  = SingleSetVar()
        self.trig_set = SingleSetVar()
    def IsAmpSet(self) -> bool:
        return self.amp_set.GetFlag()
    def IsTrigSet(self) -> bool:
        return self.trig_set.GetFlag()
    def SetAmp(self, amp: float):
        if(self.IsTrigSet()):
            raise RuntimeError("CoilSetVars::SetAmp: Trig Already Set")
        self.amp_set.SetVal(amp)
    def LockAmp(self):
        self.amp_set.SetFlag()
    def SetTrig(self):
        if(self.IsAmpSet()):
            self.trig_set.SetFlag()
        else:
            raise RuntimeError("CoilSetVars::SetTrig: Amp is Required to be Set First")
    def IsReady(self):
        return self.trig_set.GetFlag()
    def GetAmp(self):
        return amp_set.GetVal()
    def Reset(self):
        self.amp_set.Reset()
        self.trig_set.Reset()

class SuperCycle:
    def __init__(self, sender:BMWMsgSender, MsgBoxCallback):
        self._sender = sender
        self._state  = SuperCycleState.DISABLED
        self._active_coils = {}     # Coil : CoilSetVars map
        self._cycle_dur    = SingleSetVar()
        self._callback = None
        self._msg_reporting = MsgBoxCallback
    def _Reset(self):
        self._active_coils.clear()
        self._cycle_dur.Reset()
        self._state = SuperCycleState.DISABLED
    def _SendMsgToBox(self, msg: str):
        if self._msg_reporting:
            self._msg_reporting(msg)
    def _SetInternalState(self,state: SuperCycleState):
        self._state = state
    def HandleBMWMsg(self, coil: bmw.BMWCoils, sys: BMWSubSys, val):
        if coil is None or coil not in self._active_coils:
            return
        match sys:
            case bmw.BMWSubSys.TRIG:
                if bmw.TriggerState(val) == bmw.TriggerState.Enable:
                    self.SetTrigger(coil)
            case bmw.BMWSubSys.AMPL:
                if val == self._active_coils[coil].GetAmp():
                    self.LockAmplitude(coil)
                else:
                    self._SendMsgToBox(f"Super Cycle: {coil.GetName()} received a different amplitude ({val}) than requested ({self._active_coils[coil].GetAmp()})!")
            case _:
                pass

    def IsConfigurable(self) -> bool:
        return self._state == SuperCycleState.CONFIG

    def EnterConfig(self):
        if self._state != SuperCycleState.DISABLED:
            raise RuntimeError("CoilSetVar::EnterConfig: Cycle is Needs to be disabled before enabling")
        self._SetInternalState(SuperCycleState.CONFIG)

    def AddActiveCoil(self, coil: bmw.BMWCoils):
        if self.IsConfigurable() == False:
            raise RuntimeError("CoilSetVar::AddActiveCoil: Cycle is not configurable")
        if(coil is None):
            raise RuntimeError("Invalid coil given")
        self._active_coils[coil] = CoilSetVars()

    def SetCycleDur(self, dur: int):
        if self.IsConfigurable() == False:
            raise RuntimeError("CoilSetVar::SetCycleDur: Cycle is not configurable")
        self._cycle_dur.SetAndLock(dur)

    def SetAmplitude(self, coil: bmw.BMWCoils, amp: float):
        if self.IsConfigurable() == False:
            raise RuntimeError("CoilSetVar::SetAmplitude: Cycle is not configurable")
        if coil not in self._active_coils:
            raise RuntimeError("CoilSetVar::SetAmplitude: Coil is in set of active coils")
        self._active_coils[coil].SetAmp(amp)
        self._sender.SendUpdateMsg(coil, bmw.BMWSubSys.AMPL, amp)
        self._SendMsgToBox(f"Super Cycle: {coil.GetName()} amplitude Set to {amp}")

    def LockAmplitude(self, coil: bmw.BMWCoils):
        if self.IsConfigurable() == False:
            raise RuntimeError("CoilSetVar::LockAmplitude: Cycle is not configurable")
        if coil not in self._active_coils:
            raise RuntimeError("CoilSetVar::LockAmplitude: Coil is in set of active coils")
        self._active_coils[coil].LockAmp()
        self._SendMsgToBox(f"Super Cycle: {coil.GetName()} amplitude locked")
        self._PrimeCycle()
    def _PrimeCycle(self):
        if self.IsConfigurable() == False:
            raise RuntimeError("CoilSetVar::_PrimeCycle: Cycle is Must be in Config State before Priming")
        # Check to see if All Amplitudes are locked
        for coil, var in self._active_coils:
            if var.IsAmpSet() == False:
                self._SendMsgToBox(f"Super Cycle: {coil.GetName()} amplitude still unlocked")
                return
            self._sender.SendUpdateMsg(coil, bmw.BMWSubSys.TRIG, bmw.TriggerState.Enable)
        #self._SetInternalState(SuperCycleState.PRIMED)

    def CheckForTrigSet(self) -> bool:
        all_trig_set = True
        for _, var in self._active_coils:
            if var.IsReady() == False:
                all_trig_set = False
        return all_trig_set


    def SetTrigger(self, coil:bmw.BMWCoils):
        if self.IsConfigurable() == False:
            raise RuntimeError("CoilSetVar::SetTrigger: Cycle is not configurable")
        if coil not in self._active_coils:
            raise RuntimeError("CoilSetVar::SetTrigger: Coil is in set of active coils")
        self._active_coils[coil].SetTrig()
        self.CheckForTrigSet()


    def PrimeStart(self, callback):
        if callback is None:
            raise RuntimeError(f"No Callback Given!")
        self._callback = callback
        self._state  = SuperCycleStatus.NOTREADY
        for coil, ready in self.active_coils:
            self._sender.SendUpdateMsg(coil, bmw.BMWSubSys.TRIG, bmw.TriggerState.Enable)
        # Do Enable Stuff
    def Start(self):
        # do start studd
        pass
    def Disable(self):
        # Do disable stuff
        self._state  = bmw.TriggerState.Disable
        for coil, _ in self.active_coils:
            self.sender.SendUpdateMsg(coil, bmw.BMWSubSys.TRIG, bmw.TriggerState.Disable)
        self._Reset()
