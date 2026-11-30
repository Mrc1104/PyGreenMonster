import tkinter as tk
from tkinter import ttk
from datetime import datetime
from enum import IntEnum
from abc import ABC, abstractmethod
import GUI.utils as u
import GUI.Colors as gmc
from GUI.tabs.gm_tab import BaseTab
import Bindings.RemexClient as Remex
import Bindings.BMW as bmw
from GUI.tabs.gm_bmw_diag import *
from GUI.tabs.gm_timer import *

from collections import UserDict

class CoilFieldMap(UserDict):
    def __init__(self, *args, **kwargs):
        self._by_id = {}
        super().__init__(*args, **kwargs)

    def __setitem__(self, coil, field):
        super().__setitem__(coil, field)
        self._by_id[coil.GetId()] = coil

    def __delitem__(self, key):
        coil = self._resolve(key)
        del self._by_id[coil.GetId()]
        super().__delitem__(coil)

    def __getitem__(self, key):
        return super().__getitem__(self._resolve(key))

    def __contains__(self, key):
        if isinstance(key, int):
            return key in self._by_id
        return super().__contains__(key)

    def _resolve(self, key):
        if isinstance(key, int):
            if key not in self._by_id:
                raise KeyError(f"No coil found with ID: {key}")
            return self._by_id[key]
        return key
    def GetCoil(self, coil_id: int):
        if coil_id not in self._by_id:
            raise KeyError(f"No coil found with ID: {coil_id}")
        return self._by_id[coil_id]
class SuperCycle:
    def SuperCycleStatus(IntEnum):
        DISABLED = 0
        CONFIG   = 1
        PRIMED   = 2
        NOTREADY = 3
        RUNNING  = 4
        WAITING  = 5
    def __init__(self, sender:BMWMsgSender):
        self._sender = sender
        self._state  = SuperCycleStatus.DISABLED
        self._active_coils = {} # Coil : Ready {True:False} map
    def IsConfigurable(self) -> bool:
        return self._state == SuperCycleStatus.CONFIG

    def SetActiveCoil(self, coil: bmw.BMWCoils):
        if self.IsConfigurable():
            return
        self._active_coils[coil] = False

    def PrimeStart(self):
        self._state  = SuperCycleStatus.NOTREADY
        for coil, ready in self.active_coils:
            self.sender.SendUpdateMsg(coil, bmw.BMWSubSys.TRIG, bmw.TriggerState.Enable)
        # Do Enable Stuff
    def Start(self):
        # do start studd
    def Disable(self):
        # Do disable stuff
        self._state  = bmw.TriggerState.Disable
        for coil, _ in self.active_coils:
            self.sender.SendUpdateMsg(coil, bmw.BMWSubSys.TRIG, bmw.TriggerState.Disable)
        self._active_coils.clear()

class LockableButton(tk.Button, ABC):
    def __init__(self, parent, **kwargs):
        super().__init__(parent, kwargs)
    def Lock(self):
        self._entry.config(state="disable")
    def Unlock(self):
        self._entry.config(state="normal")

class EnableButton(LockableButton):
    def __init__(self, parent, coil: bmw.BMWCoils, sender: BMWMsgSender, **kwargs):
        super().__init__(parent, command = self._on_press, **kwargs)
        self._status_spec = {
                bmw.TriggerState.Disable: {"relief":"raised", "bg":gmc.red_off, "text":"Trigger " + bmw.TriggerState.Disable.name + 'd'},
                bmw.TriggerState.Enable:  {"relief":"sunken", "bg":gmc.green  , "text":"Trigger " + bmw.TriggerState.Enable.name + 'd'}
        }
        self._current = bmw.TriggerState.Disable.value

        self._coil = coil
        self._sender = sender
        self.Update(bmw.TriggerState.Disable)
    def _request_invert_state(self):
        self._sender.SendUpdateMsg(self._coil, bmw.BMWSubSys.TRIG, bmw.TriggerState(self._current^1))
    def _on_press(self):
        self._request_invert_state()
    def Update(self, state: bmw.TriggerState):
            self._current=state.value
            self.config(**self._status_spec[state])

class LabeledEntry:
    def __init__(self, parent, label, entry_val, unit: bmw.BMWUnits, enum_cls = None, rw="normal", options=None):
        self._prev_val = entry_val.get()
        self.enum_cls  = enum_cls
        self._base_label = label

        self._frame = tk.Frame(parent, bg = gmc.pewter)
        self._frame.pack(anchor='w', pady=(5,5), fill='x', expand=True)

        self._label = tk.Label(self._frame, text=label, font=("Arial", 10), bg = gmc.pewter)
        self._label.pack(side='left', padx=(0,5), expand=False)
        self.SetUnits(unit)

        self._readback = None
        self.modifiable= (rw != "readonly")
        self._is_dropdown = (options is not None)

        if self._is_dropdown:
            self._entry = tk.OptionMenu(self._frame, entry_val, *options, command = lambda x: print(f"Selected  {x}"))
            self._entry.config(width=10, font=("Arial", 10), anchor = 'w', state=rw)
            self._entry['menu'].config(font=("Arial", 10))
            self._entry.pack(side="right", fill='x', expand=True)
        else:
            if self.modifiable:
                self._readback = tk.StringVar(self._frame)
                self._rb = tk.Entry(self._frame, width=5, font=("Arial", 10), justify="center", textvariable=self._readback, state="readonly")
                self._rb.pack(side="right", fill='x', expand=True)
            else:
                self._readback = entry_val

            ## User Input validation
            vcmd  = self._get_vcmd(parent, entry_val)
            self._entry = tk.Entry(self._frame, width=10, font=("Arial", 10), justify="center", textvariable=entry_val, state=rw, validate="key" if vcmd else "none", validatecommand=vcmd)
            self._entry.pack(side="right", fill='x', expand=True)

        self._var = entry_val
    def _get_vcmd(self, parent, var):
        if isinstance(var, tk.IntVar):
            return (parent.register(self._validate_int), "%P")
        elif isinstance(var, tk.DoubleVar):
            return (parent.register(self._validate_double), "%P")
        return None

    def _validate_int(self, text : str) -> bool:
        if text in ("", "-"):
            return True
        try:
            new_val = int(text)
            self._prev_val = new_val
            return True
        except ValueError:
            return False

    def _validate_double(self, text : str) -> bool:
        if text in ("", ".", "-", "-."):
            return True
        try:
            new_val = float(text)
            self._prev_val = new_val
            return True
        except ValueError:
            return False

    def _EnumValConvert(self, val):
        if self.enum_cls is not None:
            return self.enum_cls[val].value
        return val
    def _EnumStrConvert(self, val):
        if self.enum_cls is not None:
            return self.enum_cls[val].name
        return val

    def _GetEntryVal(self):
        try:
            val = self._var.get()
        except:
            val = self._prev_val
            # Setting the value indirectly via Tk.IntVar resets the validate to None
            self._var.set(val)
            self._entry.config(validate="key")
        return val

    def Get(self):
        return self._EnumValConvert(self._GetEntryVal())

    def Lock(self):
        locked_state = "disable" if self._is_dropdown else "readonly"
        self._entry.config(state=locked_state)

    def Unlock(self):
        if not self.modifiable:
            return
        self._entry.config(state="normal")

    def SetReadback(self, val):
        if self._readback is not None:
            self._readback.set(self._EnumStrConvert(0.0))

    def SetUnits(self, unit: bmw.BMWUnits):
        self._label.config(text = f"{self._base_label} {unit.name:>{5}}")


class CoilFields:

    def __init__(self, parent, coil: bmw.BMWCoils, sender: BMWMsgSender,width=20, row=0, col=0):
        self.coil   = coil
        self.sender = sender
        self.frame = tk.Frame(parent, bg = gmc.pewter)
        self.frame.grid(row=row, column=col, padx=5, pady=5, sticky="nsew")


        title_frame = tk.Frame(self.frame, bg = gmc.steel)
        title_frame.pack(fill='x')
        self.label = tk.Label(title_frame, text=f"ID {coil.GetId()}: {coil.GetName()}", bg=gmc.steel)
        self.label.pack(side = 'top', anchor='w',padx = (10,0), fill='x')

        entry_frame = tk.Frame(self.frame, bg = gmc.pewter)
        entry_frame.pack(fill='x')

        fields_list = [
                (bmw.BMWSubSys.FREQ, "Freq", "10"  , bmw.BMWUnits.Hz, None, "normal", None, tk.IntVar),
                (bmw.BMWSubSys.AMPL, "Ampl", "0.25", bmw.BMWUnits.A       , None, "normal", None, tk.DoubleVar),
                (bmw.BMWSubSys.CYCL, "Cycles", "100" , bmw.BMWUnits.UNITLESS, None, "normal", None, tk.IntVar),
                (bmw.BMWSubSys.STAT, "Status", bmw.CoilStatus.OFF.name,    bmw.BMWUnits.UNITLESS, bmw.CoilStatus, "readonly", None, tk.StringVar),
                (bmw.BMWSubSys.WAVE, "Waveform", bmw.WaveformType.Sine.name, bmw.BMWUnits.UNITLESS, bmw.WaveformType, "normal", [w.name for w in bmw.WaveformType], tk.StringVar)
        ]
        self.entries = {}

        for key, label, default, unit, enum_cls, rw, options, var_cls in fields_list:
                if self.coil.GetType() is bmw.CoilType.Energy and label == "Ampl":
                    unit = bmw.BMWUnits.MeV
                var = var_cls(self.frame, value=default)
                self.entries[key] = LabeledEntry(entry_frame, label, var, unit, enum_cls, rw=rw, options=options)


        apply_frame = tk.Frame(self.frame, bg=gmc.pewter)
        apply_frame.pack(fill='x')
        self.apply_btn = LockableButton(apply_frame, text="Apply", width=10, font=("Arial", 10), command=self.Apply).pack(side = "left", fill='x', padx=(5,5), pady=(2,2), expand=True)

        trigger_frame = tk.Frame(self.frame, bg=gmc.pewter)
        trigger_frame.pack(fill='x', expand=True)
        self.enable_btn = EnableButton(trigger_frame, coil, sender, width = 10,font=("Arial", 10))
        self.enable_btn.pack(side='left', fill='x', padx=(5,5), pady=(1,0), expand=True)
    
    def Lock(self):
        for entry in self.entries.values():
          entry.Lock()
        self.apply_btn.Lock()
        self.enable_btn.Lock()
        
    def Unlock(self):
        for entry in self.entries.values():
          entry.Unlock()
        self.apply_btn.Unlock()
        self.enable_btn.Unlock()

    def Apply(self):
        print("Apply Button Pressed\n")
        for key, entry in self.entries.items():
            entry.Lock()
            self.sender.SendUpdateMsg(self.coil, key, entry.Get())
            entry.Unlock()
    def Update(self, sys: BMWSubSys, val):
        match sys:
            case bmw.BMWSubSys.TRIG:
                self.enable_btn.Update(bmw.TriggerState.Enable)
            case bmw.BMWSubSys.WAVE:
                self.entries[sys].SetReadback(val)
                if self.coil.GetType() is not bmw.CoilType.Energy:
                    self.entries[bmw.BMWSubSys.AMPL].SetUnits(bmw.WAVE_TO_UNIT_DICT[bmw.WaveformType(val)])
            case _:
                self.entries[sys].SetReadback(val)


class BeamMod(BaseTab):
  def __init__(self, tab):
     super().__init__(tab)
    ## Member vars
     self.coil_fields= CoilFieldMap()
     self.waveforms = ['Sine', 'Ramp']
     self.CoilManager = bmw.BeamModCoils()
     self.sender = bmw.BMWMsgSender()
     self.receiver = bmw.BMWMsgReceiver()

     #self.CreateCoilPanel(tab)
     self._super_cycle_diag = SuperCycleDialog(tab, self)
     self.CreateNotebookPanels(tab)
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
     var = tk.StringVar(value="None")
     control_frame = tk.Frame(tab, bg = "lightblue")
     control_frame.pack(side="top", fill = 'x', pady=(5,5))
     sup_cycl_en_btn  = u.BinaryButton(control_frame, "Disabled", "Enabled", self.StopSuperCycle, self.StartSuperCycle, width = 10,font=("Arial", 10))
     sup_cycl_en_btn.pack(side='left', fill='x', padx=(2,0), pady=(1,0), expand=True)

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
     self.sup_cyc_timer.SetCallback(lambda : print("Hello timer callback"))
     self.sup_cyc_timer.Start()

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
  def WaitForNextCycle(self):
      wait_dur = 10
      self.AddMsgToBox(f"Super Cycle Paused for [{FormatTime(wait_dur)}]")
      self.sup_cyc_timer.Set(wait_dur)
      self.sup_cyc_timer.SetCallback(lambda: self.RunSuperCycle())
      self._NextSuperCycle()
      self.sup_cyc_timer.Start()

  def StartSuperCycle(self):
      for coil in self.CoilManager:
        self.sender.SendUpdateMsg(coil, bmw.BMWSubSys.TRIG, bmw.TriggerState.Disable)

      # Send Stuff to Coil
      coil_data = []
      for p in self.previews:
          curr = p.Current()
          if curr is not None:
              coil_id, entry = curr
              coil_data.append((coil_id, entry.GetAmp(), entry.GetDur()))
      if coil_data is None:
        self.AddMsgToBox("Error:No Coils Selectect for Super Cycle")
        return
      duration = 0
      for coil_id, amp, dur in coil_data:
        coil = self.coil_fields.GetCoil(coil_id)
        self.sender(coil, bmw.BMWSubSys.AMPL, amp)
        duration = max(duration, dur)
      self.RunSuperCycle(duration)

      # I want to wait for a response before setting
      # Beam mod to active
      # Send Stuff to Remex
      # Disable FFB
      self.RunSuperCycle(duration)

  def RunSuperCycle(self, duration: int):
      self.sup_cyc_timer.Set(duration)
      self.sup_cyc_timer.SetCallback(lambda: self.WaitForNextCycle())
      self.sup_cyc_timer.Start()
      self.AddMsgToBox(f"Super Cycle Enabled: Cycle Duration [{FormatTime(duration)}]")

  def StopSuperCycle(self):
      self.AddMsgToBox("Super Cycle Disabled")
      self.sup_cyc_timer.Stop()
      self.sup_cyc_timer.SetCallback(lambda: self.StartSuperCycle())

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
    self.after(250, self.CheckForMsg)

  def ProcessMsg(self, coil: int | None, msg_type: bmw.BMWMsgType, msg_sys: bmw.BMWSubSys, content: int | float | str):
      match msg_type:
          case bmw.BMWMsgType.REQUEST:
              self.AddMsgToBox("REQUEST MSG handling not implemented")
          case bmw.BMWMsgType.COMMAND:
              self.AddMsgToBox("COMMAND MSG handling not implemented")
          case bmw.BMWMsgType.UPDATE:
              self.coil_fields[coil].Update(msg_sys, content)
          case bmw.BMWMsgType.ERROR:
              #self.AddMsgToBox("ERROR MSG handling not implemented")
              pass
          case _:
              self.AddMsgToBox("Unknown message type!")
      return
  def CleanUp(self):
     print("beammod::Destory called")
     self.CoilManager.Close()
        
        
     
     
