from enum import IntEnum
from Bindings.BMW import *
from GUI.Resources.gm_button import LockableButton, BinaryButton
from GUI.tabs.BMW.gm_bmw_coil import CoilPreview
from GUI.tabs.gm_timer import *
from GUI.tabs.BMW.gm_bmw_diag import *
class SuperCycleState(IntEnum):
    OFF                 = 0
    CONFIG              = 1
    WAITING_FOR_PARA_TX = 2
    WAITING_FOR_TRIG_TX = 3
    PAUSED              = 5
    ACTIVE              = 6
    IDLE                = 7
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
    def __init__(self, ampl: float):
        self._ampl     = SingleSetVar(ampl, True)
        self._ampl_confirmed = False
        self._trig_confirmed = False
    def GetAmpl(self):
        return self._ampl.GetVal()
    def ConfirmAmpl(self, confirm: bool):
        self._ampl_confirmed = confirm
    def ConfirmTrig(self, confirm: bool):
        self._trig_confirmed = confirm
    def IsTrigConfirmed(self) -> bool:
        return self._trig_confirmed
    def IsAmplConfirmed(self) -> bool:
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
        self._active_coils = {}
        self._cycle_dur    = SingleSetVar()
        self._config_cb      = None
        self._tx_wait_cb     = None
        self._activate_cb    = None
        self._idl_wait_cb    = None
        self._pause_wait_cb  = None

    def _SendMsgToBox(self, msg: str):
        if self._msg_reporting:
            self._msg_reporting(msg)
    def HandleMsg(self, coil: BeamModCoils, msg_sys: BMWSubSys, content):
      msg_sys = BMWSubSys(msg_sys)
      match msg_sys:
          case BMWSubSys.AMPL:
            self._HandleAmplUpdate(coil, content)
          case BMWSubSys.STAT:
            self._HandleStateUpdate(coil, content)
          case _:
              pass
    def _RequestTriggerState(self, trig_state: TriggerState):
        for coil, active in self._active_coils.items():
            self._sender.SendUpdateMsg(coil, BMWSubSys.TRIG, trig_state)
    def _RequestAmpl(self, coil, amp: float):
        self._sender.SendUpdateMsg(coil, BMWSubSys.AMPL, amp)


    def _HandleStateUpdate(self, coil, state: CoilStatus):
        state = CoilStatus(state)
        for active_coil, active in self._active_coils.items():
            if  active_coil == coil:
                if state == CoilStatus.TRIGGER:
                    active.ConfirmTrig(True)
                else:
                    active.ConfirmTrig(False)
    def _HandleAmplUpdate(self, coil, ampl: float):
        for active_coil, active in self._active_coils.items():
            if active_coil == coil:# and active.GetAmpl() == ampl:
                active.ConfirmAmpl(True)

    def _CheckAmplStatus(self)->bool:
        for active in self._active_coils.values():
            if not active.IsAmplConfirmed():
                return False
        return True
    def _CheckStatus(self)->bool:
        for active in self._active_coils.values():
            if not active.IsTrigConfirmed():
                return False
        return True

    def _ChangeState(self, state: SuperCycleState):
        if self._state == state:
            return
        self._SendMsgToBox(f"Super Cycle: Entering {state.name} State")
        self._state = state
        if self._state_var is not None:
            self._state_var.set( state.name )

    def _WaitForParameterTx(self):
        self._EnterTxWait(self._CheckAmplStatus, SuperCycleState.WAITING_FOR_PARA_TX, lambda : self._SendThenWaitForStateTx(TriggerState.Enable))

    def _SendThenWaitForStateTx(self, trig_state: TriggerState):
        self._RequestTriggerState(trig_state)
        self._WaitForStateTx()

    def _WaitForStateTx(self):
        self._EnterTxWait(self._CheckStatus,SuperCycleState.WAITING_FOR_TRIG_TX, self._Activate, 5000)

    def _EnterTxWait(self, condition, cycle_state: SuperCycleState, callback = None, after_dur = 3000):
        self._ChangeState( cycle_state )
        if self._enter_state_id is not None:
            self.after_cancel(self._enter_state_id)
            self._enter_state_id = None
        if not condition():
            self._enter_state_id = self.after(after_dur, self._EnterTxWait, condition, cycle_state, callback)
        else:
            if callback is not None:
                callback()


    def EnterConfig(self):
        self._ChangeState( SuperCycleState.CONFIG )
        self._ResetConfig()

    def EnterActive(self, callback):
        self._WaitForParameterTx()
        self._activate_cb = callback

    def _Activate(self):
        if self._state == SuperCycleState.OFF or self._state == SuperCycleState.ACTIVE:
            return
        self._ChangeState( SuperCycleState.ACTIVE )
        if self._activate_cb is not None:
            self._activate_cb()

    def ExitActive(self):
       if self._enter_state_id is not None:
           self.after_cancel(self._enter_state_id)
           self._enter_state_id = None
       self._ResetConfig()
       self._ChangeState( SuperCycleState.OFF )

    def EnterPause(self):
        self._RequestTriggerState(TriggerState.Disable)
        self._state_before_pause = self._state
        self._ChangeState( SuperCycleState.PAUSED )
    def EnterIdle(self):
        self._ChangeState( SuperCycleState.IDLE )

    def AttachCoil(self, coil: BeamModCoils, ampl: float):
        if self._state != SuperCycleState.CONFIG:
            return
        if coil in self._active_coils:
            return
        self._SendMsgToBox(f"Super Cycle: Loading Coil {coil.GetName()}")
        self._active_coils[coil] =  SuperCycleActiveCoil(ampl)
        self._RequestAmpl(coil, ampl)
        self._sender.SendUpdateMsg(coil, BMWSubSys.CYCL, 511)

    def SetDuration(self, dur: int):
        if self._state != SuperCycleState.CONFIG:
            return
        self._cycle_dur.SetAndLock(dur)

    def GetDuration(self):
        return self._cycle_dur.GetVal()

    def _ResetConfig(self):
       if self._state == SuperCycleState.ACTIVE:
            return
       self._RequestTriggerState(TriggerState.Disable)
       self._active_coils.clear()
       self._cycle_dur.Reset()

    def SetStatusVar(self, var: tk.StringVar):
        self._state_var = var
        self._state_var.set(self._state.name)
    def GetState(self):
        return self._state
    def GetStateBeforePause(self):
        return self._state_before_pause
