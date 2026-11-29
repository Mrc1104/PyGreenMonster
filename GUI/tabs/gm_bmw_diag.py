import tkinter as tk
from tkinter import ttk
import weakref

from GUI.tabs.gm_tab import BaseTab
import Bindings.BMW as bmw
import GUI.Colors as gmc
from GUI.Resources.gm_unicode import *



class SuperCycleDialog(BaseTab):
    def __init__(self, tab, parent):
        super().__init__(tab)
        self._parent = weakref.ref(parent)
        
        self.CreateDialogBox()
        self.CreateNotebookPanels()
        self._LoadDefaultEntryList()
        self._modified = False
    def CreateDialogBox(self):
        self.window = tk.Toplevel()
        self.CloseDialogBox()
        self.window.geometry('400x300')
        self.window.protocol("WM_DELETE_WINDOW", self.window.withdraw)
    def OpenDialogBox(self):
        self.window.deiconify()  # Reveal the window
        self.window.lift()       # Bring it to the front
        self.window.focus_force()
    def CloseDialogBox(self):
        self.window.withdraw()
    def ToggleDialogBox(self):
        if self.window.state() == "withdrawn":
            self.OpenDialogBox()
        else:
            self.CloseDialogBox()

    def CreateNotebookPanels(self):
        notebook_frame = tk.Frame(self.window, width=600, height=100, bg=gmc.green)
        notebook_frame.pack(padx=5, pady=5, fill="both", expand=True)

        self.notebook = ttk.Notebook(notebook_frame)
        self.notebook.pack(expand=True, fill="both")

        self.tab_list = {}
        self.config_list = {}
        for index, tab_name in enumerate(("Config 1", "Config 2")):
            tab = tk.Frame(self.notebook, bg=gmc.green)
            self.notebook.add(tab, text=tab_name)
            tab_list = SortedCoilList(tab)
            self.tab_list[str(tab)] = tab_list
            self.config_list[index] = tab_list

        tk.Button(notebook_frame, text="Add Coil Entry", font=("Arial", 10), bg = gmc.pewter, command=lambda: self._CreateEditPanel(self.tab_list[self.notebook.select()])).pack(fill='x', expand=True)
    def _LoadDefaultEntryList(self):
        for ll in self.tab_list.values():
            for coil in self._parent().CoilManager:
                self._AddEntryToList(ll, coil.GetName(), coil.GetId(), 0.0, 0)
    def GetEntryList(self, config_index: int) -> CoilListView:
        if config_index not in self.config_list:
            raise IndexError(f"Invalid config index: {config_index}")
        return CoilListView(self.config_list[config_index])

    def _AddEntryToList(self, entry_list: SortedCoilList, name: str, ID: int, amp: float, dur: int):
            entry_list.AddEntry(name, ID, amp, dur)

    def _EditPanelSubmit(self, var_dict, entry_list:SortedCoilList, pop_up):
        for coil, stat in var_dict.items():
            if stat.get() == 1:
                self._AddEntryToList(entry_list, coil.GetName(), coil.GetId(), 0.0,0)
        pop_up.destroy()

    def _CreateEditPanel(self, entry_list: SortedCoilList):
        pop_up = tk.Toplevel()
        pop_up.geometry('150x300')
        pop_up_var = {}
        for coil in self._parent().CoilManager:
            var = tk.IntVar()
            pop_up_var[coil] = var
            button = tk.Checkbutton(pop_up, text=coil.GetName(), variable=var, width = 15)
            button.pack(fill='x', expand = True)
        tk.Button(pop_up, text = "Submit", command = lambda: self._EditPanelSubmit(pop_up_var, entry_list, pop_up)).pack(pady=5)
    def CleanUp(self):
        pass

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


class SortedCoilList(BaseTab):
    def __init__(self, parent):
        super().__init__(parent)
        self.pack(fill='both', expand=True)
        self.columnconfigure(0, weight=1)
        self.rows = []

    def HasId(self, coil_id: int) -> bool:
        return any(existing_id == coil_id for _, _, existing_id in self.rows)

    def AddEntry(self, name: str, ID: int, amp_val: float, dur_val: int):
        # Uniqueness Entries Only
        if self.HasId(ID):
            return
        row_frame = tk.Frame(self)
        row_frame.columnconfigure(0, weight=1)

        entry = SuperCyclConfig(row_frame, name, 0.0, 0)
        entry.grid(row=0, column=0, sticky='ew')

        up_btn = button = tk.Button(row_frame, text=up_triangle, width=2, font=("Arial", 10), command=lambda rf = row_frame: self.MoveUp(rf))
        up_btn.grid(row=0, column=1, sticky='e', padx=(5))

        down_btn = button = tk.Button(row_frame, text=down_triangle, width=2, font=("Arial", 10), command=lambda rf = row_frame: self.MoveDown(rf))
        down_btn.grid(row=0, column=2, sticky='e')

        del_btn = button = tk.Button(row_frame, text=del_x_bold, width=2, font=("Arial", 10), command=lambda rf = row_frame: self.DeleteRow(rf))
        del_btn.grid(row=0, column=3, sticky='e', padx=(2, 5))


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
        return [(coil_id, entry) for coil_id, _, entry in self.rows]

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
        self.Clamp()
        return self.view[(self.index+1) % total]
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
