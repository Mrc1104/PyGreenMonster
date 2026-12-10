import tkinter as tk
from tkinter import ttk
import weakref

from GUI.tabs.gm_tab import BaseTab
import Bindings.BMW as bmw
import GUI.Colors as gmc
from GUI.Resources.gm_unicode import *
from GUI.tabs.BMW.gm_bmw_coil import SortedCoilList,CoilListView
from GUI.tabs.BMW.gm_bmw_widget import SuperCyclConfig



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
    def Lock(self):
        for ll in self.tab_list.values():
            ll.Lock()
    def Unlock(self):
        for ll in self.tab_list.values():
            ll.Unlock()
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
                self._AddEntryToList(ll, coil.GetName(), coil.GetId(), 1.0, 5)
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






