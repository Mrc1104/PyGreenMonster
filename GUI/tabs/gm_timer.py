import tkinter as tk
from tkinter import ttk
import GUI.Colors as gmc

def FormatTime(total_seconds: int):
    mins, secs = divmod(total_seconds, 60)
    return f"{mins:02d}:{secs:02d}"

class SimpleCountDown(tk.Frame):
    def __init__(self, parent, callback = None, *args, **kwargs):
        super().__init__(parent, *args, **kwargs)
        self._frame = tk.Frame(parent, bg = gmc.pewter)
        self._frame.pack(side="left", fill = 'x', padx=(5,5), pady=(5,5),expand=True)

        self._active = False
        self.remaining_time = 0
        self._timer = tk.StringVar(self._frame)
        self._timer_id = None
        self._callback = callback

        self._label = tk.Label(self._frame, textvariable=self._timer, bg=gmc.steel)
        self._label.pack(side='right', fill='x', padx=(5,5), pady=(1,0), expand=True)

    def _Update(self):
        self._timer.set(FormatTime(self.remaining_time))
    def _Run(self):
        if(self._active and self.remaining_time > 0):
            self.remaining_time -= 1
            self._Update()
            self._timer_id = self.after(1000, self._Run)
        else:
            self.Stop()
            if self._callback is not None:
                self._callback()
    def Get(self):
        return self.remaining_time
    def Set(self, value : int):
        if(self._active == True):
            return
        self.remaining_time = value
        self._Update()
    def SetCallback(self, callback):
        self._callback = callback

    def Start(self):
        if(self._active == True):
            return
        self._active = True 
        self._Run()

    def Stop(self):
        self._active = False
        if self._timer_id is not None:
            self.after_cancel(self._timer_id)
            self._timer_id = None
        self.remaining_time = 0
        self._Update()

    def Pause(self):
        self._active = False
        if self._timer_id is not None:
            self.after_cancel(self._timer_id)
            self._timer_id = None

    def SetTheme(front, back):
        self._label.config(fg = front, bg = back)
