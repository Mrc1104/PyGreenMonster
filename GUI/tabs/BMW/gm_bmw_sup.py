from enum import IntEnum
from Bindings.BMW import *
from GUI.Resources.gm_button import LockableButton, BinaryButton
from GUI.tabs.BMW.gm_bmw_coil import CoilPreview
from GUI.tabs.gm_timer import *
from GUI.tabs.BMW.gm_bmw_diag import *
class SuperCycleState(IntEnum):
    OFF            = 0
    CONFIG         = 1
    WAITING_FOR_TX = 2
    PAUSED         = 4
    ACTIVE         = 5
    IDLE           = 6
    @property
    def name(self) -> str:
        return super().name.replace("_", " ")

class SingleSetVar:
   def __init__(self, val = None, lock = False):
       self._val = val
       self._set = lock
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


class SuperCycleActiveCoil:
    def __init__(self, coil: BeamModCoils, ampl: float):
        self._coil     = SingleSetVar(coil, True)
        self._ampl     = SingleSetVar(ampl, True)
        self._ampl_confirmed = False
        self._trig_confirmed = False
    def GetAmpl(self):
        return self._ampl.GetVal()
    def GetCoil(self):
        return self._coil.GetVal()
    def ConfirmAmpl(self, confirm: bool):
        self._ampl_confirmed = confirm
    def ConfirmTrig(self, confirm: bool):
        self._trig_confirmed = confirm
    def IsTrigConfrimed(self) -> bool:
        return self._trig_confirmed
    def IsAmplConfrimed(self) -> bool:
        return self._ampl_confirmed




class SuperCycle(tk.Frame):
    def __init__(self, parent, sender:BMWMsgSender, MsgBoxCallback):
        super().__init__(parent)
        self._enter_state_id = None
        self._sender = sender
        self._msg_reporting = MsgBoxCallback

        self._state     = SuperCycleState.OFF
        self._state_var = None
        self._state_before_pause = None
        self._active_coils = []
        self._cycle_dur    = SingleSetVar()
    def _SendMsgToBox(self, msg: str):
        if self._msg_reporting:
            self._msg_reporting(msg)
    def HandleMsg(self, coil: BeamModCoils, msg_sys: BMWSubSys, content):
      match msg_sys:
          case BMWSubSys.AMPL:
            self._HandleAmplUpdate(coil, ampl)
          case BMWSubSys.TRIG:
            self._HandleTrigUpdate(ampl)
          case _:
              pass
    def _RequestTriggerState(self, trig_state: TriggerState):
        for active in self._active_coils:
            self._sender.SendUpdateMsg(active.GetCoil(), BMWSubSys.TRIG, trig_state)

    def _HandleTrigUpdate(self, coil, trig_state: TriggerState):
        for active in self._active_coils:
            if active.GetCoil() == coil:
                if trig_state == TriggerState.Enable:
                    active.ConfirmTrig(True)
                else:
                    active.ConfirmTrig(False)
    def _HandleAmplUpdate(self, coil, ampl: float):
        for active in self._active_coils:
            if active.GetCoil() == coil and active.GetAmpl() == ampl:
                active.ConfirmAmpl(True)
    def _CheckConfigStatus(self) -> bool:
        # DEBUG: DELETE ME
        return True
        for active in self._active_coils:
            if not active.IsAmplConfrimed() or not active.IsTrigConfirmed():
                return False

    def SetStatusVar(self, var: tk.StringVar):
        self._state_var = var
        self._state_var.set(self._state.name)
    def _ChangeState(self, state: SuperCycleState):
        self._state = state
        if self._state_var is not None:
            self._state_var.set( state.name )
    def EnterConfig(self):
        self._ChangeState( SuperCycleState.CONFIG )
        self._ResetConfig()
        self._SendMsgToBox("Super Cycle: Entering CONFIG mode")

    def EnterActive(self, callback):
        if self._state == SuperCycleState.OFF or self._state == SuperCycleState.ACTIVE:
            return
        if self._enter_state_id is not None:
            self._RequestTriggerState(TriggerState.Enable)
            self.after_cancel(self._enter_state_id)
            self._enter_state_id = None
        if not self._CheckConfigStatus():
            self._ChangeState( SuperCycleState.WAITING_FOR_TX )
            self._enter_state_id = self.after(250, self.EnterActive, callback)
            self._SendMsgToBox("Super Cycle: Waiting for Tx Acknowledgement")
        else:
            self._ChangeState( SuperCycleState.ACTIVE )
            self._SendMsgToBox("Super Cycle: Entering ACTIVE mode")
            if callback is not None:
                callback()
    def ExitActive(self):
       if self._enter_state_id is not None:
           self.after_cancel(self._enter_state_id)
           self._enter_state_id = None
       self._RequestTriggerState(TriggerState.Disable)
       self._ResetConfig()
       self._ChangeState( SuperCycleState.OFF )
       self._SendMsgToBox("Super Cycle: Exiting...")

    def EnterPause(self):
        self._RequestTriggerState(TriggerState.Disable)
        self._state_before_pause = self._state
        self._ChangeState( SuperCycleState.PAUSED )
        self._SendMsgToBox("Super Cycle: Entering PAUSED mode")
    def EnterIdle(self):
        self._ChangeState( SuperCycleState.IDLE )
        self._SendMsgToBox("Super Cycle: Entering IDLE mode")

    def AttachCoil(self, coil: BeamModCoils, ampl: float):
        if self._state != SuperCycleState.CONFIG:
            return
        self._active_coils.append( SuperCycleActiveCoil(coil, ampl) )
        self._sender.SendUpdateMsg(coil, BMWSubSys.AMPL, ampl)
        self._sender.SendUpdateMsg(coil, BMWSubSys.CYCL, 511)
        self._SendMsgToBox(f"Super Cycle: Loading Coil {coil.GetName()}")

    def SetDuration(self, dur: int):
        if self._state != SuperCycleState.CONFIG:
            return
        self._cycle_dur.SetAndLock(dur)

    def GetDuration(self):
        return self._cycle_dur.GetVal()

    def _ResetConfig(self):
       if self._state == SuperCycleState.ACTIVE:
            return
       self._active_coils.clear()
       self._cycle_dur.Reset()
    def GetState(self):
        return self._state
    def GetStateBeforePause(self):
        return self._state_before_pause
