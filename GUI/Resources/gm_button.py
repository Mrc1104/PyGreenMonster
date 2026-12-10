import tkinter as tk
from tkinter import ttk
import GUI.Colors as gmc
from abc import ABC, abstractmethod
class LockableButton(tk.Button, ABC):
    def __init__(self, parent, **kwargs):
        super().__init__(parent, kwargs)
    def Lock(self):
        self.config(state="disable")
    def Unlock(self):
        self.config(state="normal")

class BinaryButton(tk.Button):
    def __init__(self, parent, state1, state2, callback1 = None, callback2 = None, **kwargs):
        self._states    = [state1   , state2]
        self._callbacks = [callback1, callback2]
        self._active    = 0

        super().__init__(parent, command = self._toggle, **kwargs)
        self.config(relief="raised", bg=gmc.red_off, text=self._states[self._active])
    def _toggle(self):
        self._active ^= 1
        self._update()
    def _update(self):
        callback = self._callbacks[self._active]
        state = self._states[self._active]
        if self._active == 0:
            self.config(relief="raised", bg=gmc.red_off, text=state)
        else:
            self.config(relief="sunken", bg=gmc.green, text=state)
        if callback:
            callback()

class LockBinaryButton(LockableButton):
    def __init__(self, parent, state1, state2, callback1 = None, callback2 = None, **kwargs):
        self._states    = [state1   , state2]
        self._callbacks = [callback1, callback2]
        self._active    = 0

        super().__init__(parent, command = self._toggle, **kwargs)
        self.config(relief="raised", bg=gmc.red_off, text=self._states[self._active])
    def _toggle(self):
        self._active ^= 1
        self._update()
    def _update(self):
        callback = self._callbacks[self._active]
        state = self._states[self._active]
        if self._active == 0:
            self.config(relief="raised", bg=gmc.red_off, text=state)
        else:
            self.config(relief="sunken", bg=gmc.green, text=state)
        if callback:
            callback()
