import tkinter as tk
from tkinter import ttk
from datetime import datetime
import GUI.utils as u
import GUI.Colors as gmc
from GUI.tabs.gm_tab import BaseTab
import Bindings.RemexClient as Remex
import Bindings.BMW as bmw
from GUI.tabs.BMW.gm_bmw_diag import *
from GUI.tabs.gm_timer import *
from GUI.tabs.BMW.gm_bmw_widget import *
from GUI.tabs.BMW.gm_bmw_sup import SuperCycle, SuperCycleState
from GUI.Resources.gm_button import LockableButton, BinaryButton, LockBinaryButton
from GUI.tabs.BMW.gm_bmw_coil import CoilPreview, CoilFieldMap, CoilFields

class BeamMod(BaseTab):
  def __init__(self, tab, rocname, cMsg_server):
     super().__init__(tab)
    ## Member vars
     self.remex = Remex.RemexClient(Remex.RemexClientLib, bytes(rocname, "utf-8"), cMsg_server);
     print(f" GetBMWValue == {bmw.GetBMWValue(self.remex.GetClient(), bmw.BMWDataEnum.BMW_PHASE_CNT)}")
     print(f" SetBMWValue == {bmw.SetBMWValue(self.remex.GetClient(), bmw.BMWDataEnum.BMW_PHASE_CNT, 50)}")
     print(f" GetBMWValue == {bmw.GetBMWValue(self.remex.GetClient(), bmw.BMWDataEnum.BMW_PHASE_CNT)}")

     self.coil_fields= CoilFieldMap()
     self.waveforms = ['Sine', 'Ramp']
     self.CoilManager = bmw.BeamModCoils()
     self.sender = bmw.BMWMsgSender()
     self.receiver = bmw.BMWMsgReceiver()
     self.msg_check_id = None
     self._super_cycle = SuperCycle(tab, self.sender, lambda msg: self.AddMsgToBox(msg))
     self._super_cycle_active = False
     self._SUPER_CYCLE_WAIT_DURATION = 60
     # Tmp Debug code
     #for coil in self.CoilManager:
        #self.coil_fields[coil] = True

     top_status_bar = tk.Frame(tab, bg = gmc.green)
     top_status_bar.pack(side="top", fill = 'x', expand =True)

     bottom_frame = tk.Frame(tab, bg = gmc.green)
     bottom_frame.pack(side="bottom", fill = 'both', expand =True)

     self._FFB_active = tk.BooleanVar(value = True)
     self._MasterSwitch_active = tk.BooleanVar(value = False)

     tk.Radiobutton(top_status_bar, text = "FFB Active"    , font=("Arial", 8), variable = self._FFB_active, value = True, state = "disabled", bg = gmc.green, disabledforeground="black").pack(side='left', padx=(2,2), pady=(1,0))
     tk.Radiobutton(top_status_bar, text = "BeamMod Active", font=("Arial", 8), variable = self._MasterSwitch_active, value = True, state = "disabled", bg = gmc.green, disabledforeground="black").pack(side='right', padx=(2,2), pady=(1,0))

     self.CreateCoilPanel(bottom_frame)
     self._super_cycle_diag = SuperCycleDialog(bottom_frame, self)
     self.CreateNotebookPanels(bottom_frame)


     self.CheckForMsg()

  def CreateCoilPanel(self, frame):
     ## Coil Frame
     coils_frame = tk.Frame(frame, width=600, height=400, bg=gmc.green)
     coils_frame.pack(padx=5, pady=5, fill="both", expand=True)
     coils_grid  = tk.Frame(coils_frame, bg=gmc.green)
     coils_grid.pack(fill="both", expand=True)
     
     ## Coil Fields
     MAX_COLUMNS = 4
     for index, coil in enumerate(self.CoilManager):
         row = index // MAX_COLUMNS
         col = index % MAX_COLUMNS
         coils_grid.grid_columnconfigure(col, weight=1)
         coils_grid.grid_rowconfigure(row, weight=1)
         self.coil_fields[coil] = CoilFields(coils_grid, coil,self.sender, 20, row, col)

  def CreateNotebookPanels(self, frame):
     notebook_frame = tk.Frame(frame, width=600, height=100, bg=gmc.green)
     notebook_frame.pack(padx=5, pady=5, fill="both", expand=True)
     notebook = ttk.Notebook(notebook_frame)
     notebook.pack(expand=True, fill="both")
     self.CreateMsgBoxPanel(notebook, notebook_frame)
     self.CreateSuperCyclePanel(notebook, notebook_frame)

  def CreateSuperCyclePanel(self, notebook, frame):
     ## SuperCycle Frame
     tab = tk.Frame(frame, bg="lightblue")
     control_frame = tk.Frame(tab, bg = "lightblue")
     control_frame.pack(side="top", fill = 'x', pady=(5,5))

     self.sup_cycl_en_btn  = LockBinaryButton(control_frame, "Disabled", "Enabled", self._Btn_DisableSuperCycle, self._Btn_EnableSuperCycle, width = 10,font=("Arial", 10))
     self.sup_cycl_en_btn.pack(side='left', fill='x', padx=(2,0), pady=(1,0), expand=True)

     self.sup_cycle_start = LockableButton(control_frame, text="Start", font=("Arial", 10), command = self._Btn_StartSuperCycle, bg = gmc.green, relief = 'groove')
     self.sup_cycle_start.pack(side = 'left', fill = 'x', padx=(2,0), pady=(1,0), expand=True)

     self.sup_cycle_stop = LockableButton(control_frame, text="Stop", font=("Arial", 10), command = self._Btn_StopSuperCycle, bg = gmc.red_off, relief='groove')
     self.sup_cycle_stop.pack(side = 'left', fill = 'x', padx=(2,0), pady=(1,0), expand=True)

     self.sup_cycle_pause = LockableButton(control_frame, text="Pause", font=("Arial", 10), command = self._Btn_PauseSuperCycle, bg = gmc.timer_yellow, relief='groove')
     self.sup_cycle_pause.pack(side = 'left', fill = 'x', padx=(2,0), pady=(1,0), expand=True)

     sup_cycle_status = tk.StringVar()
     sup_cycle_stat_lbl = tk.Label(control_frame, textvariable = sup_cycle_status, relief = 'sunken')
     sup_cycle_stat_lbl.pack(side = 'left', fill = 'x', padx=(5,5), pady=(1,0), expand=True)

     self._super_cycle.SetStatusVar(sup_cycle_status)
     self._Btn_DisableSuperCycle()

     cycle_frame = tk.Frame(tab, bg = "lightblue")
     cycle_frame.pack(side="top", fill = 'x', pady=(2,0))

     left_controls = tk.Frame(cycle_frame, bg = "lightblue")
     left_controls.pack(side="left", fill = 'x', pady=(2,0))

     btn_frame = tk.Frame(left_controls, bg = "lightblue")
     btn_frame.pack(side='top', fill = 'x', padx=(5,5), pady=(1,0))

     sup_cycl_diag = LockableButton(btn_frame, text="Sup. Cycle Config", font=("Arial", 10), bg = gmc.pewter, command=self._super_cycle_diag.ToggleDialogBox)
     sup_cycl_diag.pack(side='left', fill='x', padx=(5,5), pady=(1,0), expand=True)

     refresh_btn = LockableButton(btn_frame, text=refresh, font=("Arial", 10),bg = gmc.pewter, command=self._RefreshPreview)
     refresh_btn.pack(side='left')

     timer_frame = tk.Frame(left_controls, bg = "lightblue")
     timer_frame.pack(side='top', fill = 'x', padx=(5,5), pady=(1,0))
     self.sup_cyc_timer = SimpleCountDown(timer_frame)

     self.CreateSuperCyclePreview(cycle_frame)
     notebook.add(tab, text="Super Cycle")


  def CreateSuperCyclePreview(self, frame):
      self.previews = [
              CoilPreview(self._super_cycle_diag.GetEntryList(0)),
              CoilPreview(self._super_cycle_diag.GetEntryList(1))
      ]

      self.preview_frame = tk.Frame(frame, bg = "lightblue")
      self.preview_frame.pack(side='left',  expand = True)
      self._RefreshPreview()
  def _RefreshPreview(self):
      self.DrawSupCycleList(self.preview_frame)
  def _NextSuperCycle(self):
      for preview in self.previews:
          preview.Next()
      self._RefreshPreview()
  def _Btn_EnableSuperCycle(self):
      for coil_entry in self.coil_fields.values():
          coil_entry.Lock()
      self.sup_cycle_start.Unlock()
      self.sup_cycle_stop.Lock()
      self.sup_cycle_pause.Lock()
  def _Btn_DisableSuperCycle(self):
      for coil_entry in self.coil_fields.values():
          coil_entry.Unlock()
      self.sup_cycle_start.Lock()
      self.sup_cycle_stop.Lock()
      self.sup_cycle_pause.Lock()
  def _Btn_StartSuperCycle(self):
      self.sup_cycl_en_btn.Lock()
      self.sup_cycle_start.Lock()
      self.sup_cycle_stop.Unlock()
      self.sup_cycle_pause.Unlock()
      self._super_cycle_diag.Lock()
      self._StartUpSuperCycle()
  def _Btn_StopSuperCycle(self):
      self.sup_cycl_en_btn.Unlock()
      self.sup_cycle_start.Unlock()
      self.sup_cycle_stop.Lock()
      self.sup_cycle_pause.Lock()
      self._super_cycle_diag.Unlock()
      self.sup_cycle_pause.config(text="Pause", command = self._Btn_PauseSuperCycle)
      self._super_cycle_active = False
      self._super_cycle.ExitActive()
      self.sup_cyc_timer.Stop()
  def _Btn_PauseSuperCycle(self):
      # Pause logic goes here
      self.sup_cycle_start.Unlock()
      self.sup_cyc_timer.Pause()
      self._super_cycle.EnterPause()
      self.sup_cycle_pause.config(text="Resume", command = self._Btn_ResumeSuperCycle)
  def _Btn_ResumeSuperCycle(self):
      # Resume logic goes here
      remaining_time = self.sup_cyc_timer.Get()
      prev_state = self._super_cycle.GetStateBeforePause()
      if prev_state and prev_state is not SuperCycleState.IDLE:
        self._super_cycle.EnterActive(lambda: self._RunSuperCycle(remaining_time))
      else:
        self._super_cycle.EnterIdle()
      self.sup_cyc_timer.Start()
      self.sup_cycle_pause.config(text="Pause", command = self._Btn_PauseSuperCycle)

  def _StartUpSuperCycle(self):
      self._super_cycle_active = True
      self._LoadSuperCycleConfig()
      dur = self._super_cycle.GetDuration()
      self._super_cycle.EnterActive(lambda: self._RunSuperCycle(dur))

  def _LoadSuperCycleConfig(self):
      self._super_cycle.EnterConfig()
      for p in self.previews:
        curr = p.Current()
        duration = 0.0
        if curr is None:
            return
        coil_id, entry = curr
        coil = self.coil_fields.GetCoil(coil_id)
        amp  = entry.GetAmp()
        self._super_cycle.AttachCoil(coil, amp)
        duration = max(entry.GetDur(), duration)
      self._super_cycle.SetDuration(duration)

  def _RunSuperCycle(self, duration: int):
      ###############
      # Disable FFB #
      ###############
      self.sup_cyc_timer.Set(duration)
      self.sup_cyc_timer.SetCallback( self.WaitForNextCycle )
      self.sup_cyc_timer.Start()
      self.AddMsgToBox(f"Super Cycle Enabled: Cycle Duration [{FormatTime(duration)}]")

  def WaitForNextCycle(self):
      self._super_cycle.ExitActive()
      ###############
      # Enable  FFB #
      ###############

      self._NextSuperCycle()
      self._LoadSuperCycleConfig()
      dur = self._super_cycle.GetDuration()

      self.AddMsgToBox(f"Super Cycle Paused for [{FormatTime(self._SUPER_CYCLE_WAIT_DURATION)}]")
      self.sup_cyc_timer.Set(self._SUPER_CYCLE_WAIT_DURATION)
      ## I heard you liked lambdas...
      self.sup_cyc_timer.SetCallback(
              lambda: self._super_cycle.EnterActive(
                  lambda: self._RunSuperCycle(dur)) )
      self.sup_cyc_timer.Start()
      self._super_cycle.EnterIdle()


  def DrawSupCycleList(self, frame):
      for widget in frame.winfo_children():
         widget.destroy()
      labels = ("Current", "Next")
      for idx, preview in enumerate(self.previews):
        base_col = 2*idx
        tk.Label(
            frame, text=f"Config {idx + 1}",
            font=("Arial", 10, "bold"), bg="lightblue"
        ).grid(row=0, column=base_col, columnspan=2, sticky="ew", padx=(6 if idx > 0 else 2, 2))
        for row_idx, (coil_id, entry) in enumerate(preview.VisiblePair()):
          grid_row = row_idx + 1
          tk.Label(frame, text=labels[row_idx],font=("Arial", 10), bg = "lightblue", anchor='w').grid(
                  row=grid_row, column = base_col, sticky='w', padx=(2,4)
          )
          local_row = SuperCyclConfig(frame, entry.GetName(), entry.GetAmp(), entry.GetDur(), "disabled", 5).grid(
                  row = grid_row, column = base_col+1, sticky="ew"
          )
  def CreateMsgBoxPanel(self, notebook, frame):
     ## Msg Box
     msg_frame = tk.Frame(frame, width=600, height=100, bg=gmc.steel)
     msg_frame.pack(padx=5, pady=5, fill="both", expand=True)
     v_scroll = tk.Scrollbar(msg_frame)
     v_scroll.pack(side="right", fill='y')
     h_scroll = tk.Scrollbar(msg_frame,  orient="horizontal")
     h_scroll.pack(side="bottom", fill='x')
     self.msg_list = tk.Listbox(msg_frame, bg="lightblue", xscrollcommand = h_scroll.set, yscrollcommand = v_scroll.set)
     self.msg_list.pack(side="left", fill="both", expand=True)
     v_scroll.config(command = self.msg_list.yview)
     h_scroll.config(command = self.msg_list.xview)
     notebook.add(msg_frame, text="Log")
  def AddMsgToBox(self, msg):
      if msg is None:
          return
      tstmp_msg = f"[{datetime.now().strftime("%H:%M")}] {msg}"
      if self.msg_list.size() >= 100:
        self.msg_list.delete(0)
      self.msg_list.insert('end', tstmp_msg)
      self.msg_list.see('end')


  def CheckForMsg(self):
    while (msg := self.receiver.CheckForMsg()) is not None:
          coil, msg_type, msg_sys, content = self.receiver.ParseMsg(msg)
          self.AddMsgToBox(self.receiver.FormatParsedMsg(coil, msg_type, msg_sys, content))
          self.ProcessMsg(coil, msg_type, msg_sys, content)
          bmw.DeleteMsg(msg)
    self.msg_check_id = self.after(33, self.CheckForMsg)

  def ProcessMsg(self, coil: int | None, msg_type: bmw.BMWMsgType, msg_sys: bmw.BMWSubSys, content: int | float | str):
      tmp = bmw.BMWCoils(coil)
      print(f"msg sys = {msg_sys.name} content = {content}")
      match msg_type:
          case bmw.BMWMsgType.REQUEST:
              self.AddMsgToBox("REQUEST MSG handling not implemented")
          case bmw.BMWMsgType.COMMAND:
              self.AddMsgToBox("COMMAND MSG handling not implemented")
          case bmw.BMWMsgType.UPDATE:
              self.ProcessUpdateMsg(tmp, msg_sys, content)
          case bmw.BMWMsgType.ERROR:
              #self.AddMsgToBox("ERROR MSG handling not implemented")
              pass
          case bmw.BMWMsgType.ACK:
              self._super_cycle.HandleMsg(coil, msg_sys, content)
          case _:
              self.AddMsgToBox("Unknown message type!")
      return
  def ProcessUpdateMsg(self, coil, msg_sys, content):
    match msg_sys:
        case bmw.BMWSubSys.FREQ:
            pass
        case bmw.BMWSubSys.AMPL:
            pass
        case bmw.BMWSubSys.CYCL:
            pass
        case bmw.BMWSubSys.WAVE:
            pass
        case bmw.BMWSubSys.TRIG:
            pass
        case bmw.BMWSubSys.STAT:
            pass
        case bmw.BMWSubSys.ERRO:
            pass
        case _:
            self.AddMsgToBox(f"Unknown UPDATE MSG sub system sub_sys = {msg_sys}")
            return
    self.coil_fields[coil].Update(msg_sys, content)
    self._super_cycle.HandleMsg(coil, msg_sys, content)

  def CleanUp(self):
     if self.msg_check_id is not None:
        self.after_cancel(self.msg_check_id)
        self.msg_check_id = None
     self.CoilManager.Close()
        
        
     
     
