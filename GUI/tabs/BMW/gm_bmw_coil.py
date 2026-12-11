import tkinter as tk
from tkinter import ttk
from collections import UserDict

from GUI.tabs.gm_tab import BaseTab
from GUI.tabs.BMW.gm_bmw_diag import *
import Bindings.BMW as bmw
from GUI.tabs.BMW.gm_bmw_widget import SuperCyclConfig
from GUI.tabs.BMW.gm_bmw_widget import *

class SortedCoilList(BaseTab):
    def __init__(self, parent):
        super().__init__(parent)
        self.pack(fill='both', expand=True)
        self.columnconfigure(0, weight=1)
        self.rows = []
        self.buttons = []

    def HasId(self, coil_id: int) -> bool:
        return any(existing_id == coil_id for _, _, existing_id in self.rows)

    def AddEntry(self, name: str, ID: int, amp_val: float, dur_val: int):
        # Uniqueness Entries Only
        if self.HasId(ID):
            return
        row_frame = tk.Frame(self)
        row_frame.columnconfigure(0, weight=1)

        entry = SuperCyclConfig(row_frame, name, amp_val, dur_val)
        entry.grid(row=0, column=0, sticky='ew')

        up_btn = tk.Button(row_frame, text=up_triangle, width=2, font=("Arial", 10), command=lambda rf = row_frame: self.MoveUp(rf))
        up_btn.grid(row=0, column=1, sticky='e', padx=(5))

        down_btn = tk.Button(row_frame, text=down_triangle, width=2, font=("Arial", 10), command=lambda rf = row_frame: self.MoveDown(rf))
        down_btn.grid(row=0, column=2, sticky='e')

        del_btn = tk.Button(row_frame, text=del_x_bold, width=2, font=("Arial", 10), command=lambda rf = row_frame: self.DeleteRow(rf))
        del_btn.grid(row=0, column=3, sticky='e', padx=(2, 5))

        self.buttons.append((up_btn, down_btn, del_btn))
        self.rows.append((row_frame, entry, ID))
        self._RefreshLayout()
    def _RefreshLayout(self):
        for r, (row_frame, _, _) in enumerate(self.rows):
            row_frame.grid(row=r, column=0, sticky='ew')

    def _GetIndex(self, row_frame):
        return next(i for i, (rf, _, _) in enumerate(self.rows) if rf is row_frame)

    def MoveUp(self, row_frame):
        idx = self._GetIndex(row_frame)
        if idx > 0:
            self.rows[idx], self.rows[idx - 1] = self.rows[idx - 1], self.rows[idx]
            self._RefreshLayout()

    def MoveDown(self, row_frame):
        idx = self._GetIndex(row_frame)
        if idx < len(self.rows) - 1:
            self.rows[idx], self.rows[idx + 1] = self.rows[idx + 1], self.rows[idx]
            self._RefreshLayout()

    def DeleteRow(self, row_frame):
        idx = self._GetIndex(row_frame)
        _, entry, _ = self.rows.pop(idx)
        entry.CleanUp()
        row_frame.destroy()  # Removes the row frame and all child widgets from the UI
        self._RefreshLayout()
    def GetId(self) -> int:
        return self.id
    def GetEntries(self) -> list:
        return [(coil_id, entry) for _, entry, coil_id in self.rows]
    def Lock(self):
        for _, entry, _ in self.rows:
            entry.Lock()
        for up_btn, down_btn, del_btn in self.buttons:
            up_btn.config(state   = "disabled")
            down_btn.config(state = "disabled")
            del_btn.config(state  = "disabled")
    def Unlock(self):
        for _, entry,_ in self.rows:
            entry.Unlock()
        for up_btn, down_btn, del_btn in self.buttons:
            up_btn.config(state   = "normal")
            down_btn.config(state = "normal")
            del_btn.config(state  = "normal")

    def CleanUp(self):
        pass



class CoilListView:
    def __init__(self, coil_list: SortedCoilList):
        self._list = coil_list
    def __iter__(self):
        for _, entry, coil_id in self._list.rows:
            yield (coil_id, entry)
    def __len__(self):
        return len(self._list.rows)
    def __getitem__(self, index):
        _, entry, coil_id = self._list.rows[index]
        return (coil_id, entry)
class CoilPreview:
    def __init__(self, view:CoilListView):
        self.view  = view
        self.index = 0
    def __len__(self)->int:
        return len(self.view)
    def Clamp(self):
        total = len(self.view)
        self.index = (self.index % total) if total > 0 else 0
    def Current(self):
        total = len(self.view)
        if total == 0:
            return None
        self.Clamp()
        return self.view[self.index]
    def Next(self):
        total = len(self.view)
        if total == 0:
            return None
        self.index = (self.index+1) % total
    def VisiblePair(self)->list:
        total = len(self.view)
        if total == 0:
            return []
        self.Clamp()
        return [self.view[(self.index + offset) % total] for offset in range(2)]
    def Step(self):
        total = len(self.view)
        if total > 0:
            self.index = (self.index + 1) % total
        return self.Current()
    def Reset(self):
        self.index = 0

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
        self.apply_btn = LockableButton(apply_frame, text="Apply", width=10, font=("Arial", 8), command=self.Apply)
        self.apply_btn.pack(side = "left", fill='x', padx=(5,5), pady=(2,2), expand=True)

        trigger_frame = tk.Frame(self.frame, bg=gmc.pewter)
        trigger_frame.pack(fill='x', expand=True)
        self.enable_btn = EnableButton(trigger_frame, coil, sender, width = 10,font=("Arial", 8))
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
        for key, entry in self.entries.items():
            entry.Lock()
            self.sender.SendUpdateMsg(self.coil, key, entry.Get())
            entry.Unlock()
    def Update(self, sys: BMWSubSys, val):
        match sys:
            case bmw.BMWSubSys.STAT:
                val = bmw.CoilStatus(val)
                if val == bmw.CoilStatus.TRIGGER:
                    self.enable_btn.Update(bmw.TriggerState.Enable)
                else:
                    self.enable_btn.Update(bmw.TriggerState.Disable)
                self.entries[sys].SetReadback(val)
            case bmw.BMWSubSys.WAVE:
                self.entries[sys].SetReadback(val)
                if self.coil.GetType() is not bmw.CoilType.Energy:
                    self.entries[bmw.BMWSubSys.AMPL].SetUnits(bmw.WAVE_TO_UNIT_DICT[bmw.WaveformType(val)])
            case bmw.BMWSubSys.TRIG:
                pass
            case _:
                self.entries[sys].SetReadback(val)



