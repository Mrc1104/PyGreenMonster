import tkinter as tk
from tkinter import ttk
import Bindings.BMW as bmw
from GUI.Resources.gm_button import LockableButton
import GUI.Colors as gmc
from GUI.tabs.gm_tab import BaseTab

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
        self._frame.pack(anchor='w', pady=(2,2), fill='x', expand=True)

        self._label = tk.Label(self._frame, text=label, font=("Arial", 8), bg = gmc.pewter)
        self._label.pack(side='left', padx=(0,5), expand=False)
        self.SetUnits(unit)

        self._readback = None
        self.modifiable= (rw != "readonly")
        self._is_dropdown = (options is not None)

        if self._is_dropdown:
            self._entry = tk.OptionMenu(self._frame, entry_val, *options, command = lambda x: print(f"Selected  {x}"))
            self._entry.config(width=10, font=("Arial", 8), anchor = 'w', state=rw)
            self._entry['menu'].config(font=("Arial", 8))
            self._entry.pack(side="right", fill='x', expand=True)
        else:
            if self.modifiable:
                self._readback = tk.StringVar(self._frame)
                self._rb = tk.Entry(self._frame, width=5, font=("Arial", 8), justify="center", textvariable=self._readback, state="readonly")
                self._rb.pack(side="right", fill='x', expand=True)
            else:
                self._readback = entry_val

            ## User Input validation
            vcmd  = self._get_vcmd(parent, entry_val)
            self._entry = tk.Entry(self._frame, width=10, font=("Arial", 8), justify="center", textvariable=entry_val, state=rw, validate="key" if vcmd else "none", validatecommand=vcmd)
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
            print(f" _EnumValConvert[{val}] = {self.enum_cls[val]}")
            return self.enum_cls[val].value
        return val
    def _EnumStrConvert(self, val):
        if self.enum_cls is not None:
            print(f" _EnumValConvert({val}) = {self.enum_cls(val)}")
            return self.enum_cls(val).name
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
            self._readback.set(self._EnumStrConvert(val))

    def SetUnits(self, unit: bmw.BMWUnits):
        self._label.config(text = f"{self._base_label} {unit.name:>{5}}")


class SuperCyclConfig(BaseTab):
    def __init__(self, parent, name: str, amp_val: float, dur_val: int, rw = "normal", entry_width: int = 12):
        super().__init__(parent)

        self.name    = name
        self.amp_var = tk.DoubleVar(value=amp_val)
        self.dur_var = tk.IntVar(value=dur_val)


        # Configure 3 columns: equal width for the two entry boxes
        self.columnconfigure(0, weight=1, uniform="cols")
        self.columnconfigure(1, weight=1, uniform="cols")
        self.columnconfigure(2, weight=1, uniform="cols")

        tk.Label(self, text=name, font=("Arial", 10), bg = gmc.pewter).grid(row=0, column=0, sticky="ew", padx=2)


        self.amp_entry = tk.Entry(
            self, textvariable=self.amp_var, width=entry_width,
            font=("Arial", 10), justify="right", state=rw
            , validate="key", validatecommand=(parent.register(self._validate_double), "%P")
        )
        self.amp_entry.grid(row=0, column=1, sticky="ew", padx=(2, 5))

        self.dur_entry = tk.Entry(
            self, textvariable=self.dur_var, width=entry_width,
            font=("Arial", 10), justify="right", state=rw
            , validate="key", validatecommand=(parent.register(self._validate_int), "%P")
        )
        self.dur_entry.grid(row=0, column=2, sticky="ew", padx=2)

    def GetName(self)->str:
        return self.name
    def GetAmp(self) -> float:
        return self.amp_var.get()
    def GetDur(self) -> int:
        return self.dur_var.get()
    def Lock(self):
        self.amp_entry.config(state="readonly")
        self.dur_entry.config(state="readonly")
    def Unlock(self):
        self.amp_entry.config(state="normal")
        self.dur_entry.config(state="normal")

    def CleanUp(self):
        pass

    def _validate_int(self, text : str) -> bool:
        if text in (""):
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
