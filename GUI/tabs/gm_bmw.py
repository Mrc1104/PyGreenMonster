import tkinter as tk
from tkinter import ttk
import GUI.utils as u
import GUI.Colors as gmc
from GUI.tabs.gm_tab import BaseTab
import Bindings.RemexClient as Remex
import Bindings.BMW as bmw

class LabeledEntry:
    def __init__(self, parent, label, entry_val, rw="normal", options=None):
        self._frame = tk.Frame(parent, bg = gmc.pewter)
        self._frame.pack(anchor='w', pady=(5,5), fill='x', expand=True)

        self._label = tk.Label(self._frame, text=label, font=("Arial", 10), bg = gmc.pewter)
        self._label.pack(side='left', padx=(0,5), expand=False)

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
            vcmd = self._get_vcmd(parent, entry_val)
            self._entry = tk.Entry(self._frame, width=10, font=("Arial", 10), justify="center", textvariable=entry_val, state=rw, validate="key" if vcmd else "none", validatecommand=vcmd)
            self._entry.pack(side="right", fill='x', expand=True)

        self._var = entry_val
    def _get_vcmd(self, parent, var):
        if isinstance(var, tk.IntVar):
            return (parent.register(self._validate_int), "%P")
        elif isinstance(var, tk.DoubleVar):
            vcmd = (parent.register(self._validate_float), "%P")
        return None
    @staticmethod
    def _validate_int(text : str) -> bool:
        if text in ("", "-"):
            return True
        try:
            int(text)
            return True
        except ValueError:
            return False
    @staticmethod
    def _validate_double(text : str) -> bool:
        if text in ("", "-", ".", "-."):
            return True
        try:
            float(text)
            return true
        except ValueError:
            return False


    def Get(self):
        return self._var.get()
    def Lock(self):
        locked_state = "disable" if self._is_dropdown else "readonly"
        self._entry.config(state=locked_state)
    def Unlock(self):
        if not self.modifiable:
            return
        self._entry.config(state="normal")
    def SetReadback(self, val):
        if self._readback is not None:
            self._readback.set(val)


class CoilFields:

    def __init__(self, parent, coil: bmw.BMWCoils, width=20, row=0, col=0):
        self.frame = tk.Frame(parent, bg = gmc.pewter)
        self.frame.grid(row=row, column=col, padx=5, pady=5, sticky="nsew")


        title_frame = tk.Frame(self.frame, bg = gmc.steel)
        title_frame.pack(fill='x')
        self.label = tk.Label(title_frame, text=f"ID {coil.GetId()}: {coil.GetName()}", bg=gmc.steel)
        self.label.pack(side = 'top', anchor='w',padx = (10,0), fill='x')

        entry_frame = tk.Frame(self.frame, bg = gmc.pewter)
        entry_frame.pack(fill='x')

        fields_list = [
                (bmw.BMWSubSys.Freq, "Freq [Hz]", "10"  , "normal", None, tk.IntVar),
                (bmw.BMWSubSys.Ampl, "Ampl [A] ", "0.25", "normal", None, tk.IntVar),
                (bmw.BMWSubSys.Cycl, "Cycles   ", "100" , "normal", None, tk.IntVar),
                (bmw.BMWSubSys.Wave, "Status   ", bmw.CoilStatus.OFF.name   , "readonly", None, tk.StringVar),
                (bmw.BMWSubSys.Stat, "Waveform ", bmw.WaveformType.Sine.name, "normal", [w.name for w in bmw.WaveformType], tk.StringVar)
        ]
        self.vars    = {}
        self.entries = {}

        for key, label, default, rw, options, var_cls in fields_list:
                var = var_cls(self.frame, value=default)
                self.vars[key] = var
                self.entries[key] = LabeledEntry(entry_frame, label, var, rw=rw, options=options)

        self.entries[bmw.BMWSubSys.Freq].SetReadback(50)

        apply_frame = tk.Frame(self.frame, bg=gmc.pewter)
        apply_frame.pack(fill='x')
        tk.Button(apply_frame, text="Apply", width=10, font=("Arial", 10), command=self.Apply).pack(side = "left", fill='x', padx=(5,5), pady=(2,2), expand=True)
        trigger_frame = tk.Frame(self.frame, bg=gmc.pewter)
        trigger_frame.pack(fill='x', expand=True)
        self.enable_btn = u.BinaryButton(trigger_frame, "Trigger Disable ", "Trigger Enable", width = 10,font=("Arial", 10))
        self.enable_btn.pack(side='left', fill='x', padx=(5,5), pady=(1,0), expand=True)
    
    def Lock(self):
        for entry in self.entries.values():
          entry.Lock()
    def Unlock(self):
        for entry in self.entries.values():
          entry.Unlock()
    def Apply(self):
        print("Apply Button Pressed\n")
        for entry in self.entries.values():
            entry.Lock()
            # Send
            entry.Unlock()



class BeamMod(BaseTab):
  def __init__(self, tab):
     super().__init__(tab)
    ## Member vars
     self.coil_fields= {} # will be filled later
     self.waveforms = ['Sine', 'Ramp']
     self.CoilManager = bmw.BeamModCoils()
     self.sender = bmw.BMWMsgSender()
     self.receiver = bmw.BMWMsgReceiver()
     for coil in self.CoilManager:
          print(f"coil name = {coil.GetName()}")

     self.CreateCoilPanel(tab)
     self.CreateSuperCyclePanel(tab)
     self.CheckForMsg()

  def CreateCoilPanel(self, frame):
     tk.Label(frame, text="Coils", bg=gmc.green).pack(anchor="nw", pady=(5,0))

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

         field = CoilFields(coils_grid, coil, 20, row, col)
         self.coil_fields[coil] = field
  def CreateSuperCyclePanel(self, frame):
     ## SuperCycle Frame
     cycle_frame = tk.Frame(frame, width=600, height=100, bg=gmc.green)
     cycle_frame.pack(padx=5, pady=5, fill="both", expand=True)
     cycle_notebook = ttk.Notebook(cycle_frame)
     cycle_notebook.pack(expand=True, fill="both")
     sup_cyc_tab = tk.Frame(cycle_notebook, bg="lightblue")
     sup_cyc_var = tk.StringVar(value="None")
     for tool in ["Resizing", "Rotating"]:
         tk.Radiobutton(
             sup_cyc_tab,
             text=tool,
             variable=sup_cyc_var,
             value=tool,
             bg="lightblue",
             ).pack(anchor="w", padx=20, pady=5)


     cycle_notebook.add(sup_cyc_tab, text="Super Cycle")

  def CheckForMsg(self):
    while (msg := self.receiver.CheckForMsg()) is not None:
          print("Message received!")
          self.receiver.PrintMsg(msg)
    print("No new messages")
    self.after(1000, self.CheckForMsg)

  def SendExampleMsg(self):
    for coil in self.CoilManager:
        self.sender.Send(bmw.CreateMsg(coil, bmw.BMWMsgType(0), bmw.BMWSubSys(0), Msg.CreateDblMsg(0.0)))
        break
    return

  def CleanUp(self):
     print("beammod::Destory called")
     self.CoilManager.Close()
        
        
     
     
