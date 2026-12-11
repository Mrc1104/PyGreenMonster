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
    def _SendMsgToBox(self, msg: str):
        if self._msg_reporting:
            self._msg_reporting(msg)
    def HandleMsg(self, coil: BeamModCoils, msg_sys: BMWSubSys, content):
      print(f"Sup Cycle: HandleMsg received msg_sys: {BMWSubSys(msg_sys).name} with content {content}")
      msg_sys = BMWSubSys(msg_sys)
      match msg_sys:
          case BMWSubSys.AMPL:
            print("UHH HELLO AMPL HandleMsg")
            self._HandleAmplUpdate(coil, content)
          case BMWSubSys.TRIG:
            print("UHH HELLO trig HandleMsg")
            self._HandleTrigUpdate(coil, content)
          case _:
              print("UHH HELLO HandleMsg")
              pass
    def _RequestTriggerState(self, trig_state: TriggerState):
        for coil, active in self._active_coils.items():
            self._sender.SendUpdateMsg(coil, BMWSubSys.TRIG, trig_state)
    def _RequestAmpl(self):
        for coil, active in self._active_coils.items():
            self._sender.SendUpdateMsg(coil, BMWSubSys.AMPL, active.GetAmpl())


    def _HandleTrigUpdate(self, coil, trig_state: TriggerState):
        trig_state = TriggerState(trig_state)
        print(f"_HandleTrigUpdate received trigger state {trig_state.name}")
        for active_coil, active in self._active_coils.items():
            if  active_coil == coil:
                if trig_state == TriggerState.Enable:
                    print(f"_HandleTrigUpdate trig_state == TriggerState.Enable")
                    active.ConfirmTrig(True)
                else:
                    print(f"_HandleTrigUpdate trig_state != TriggerState.Enable")
                    active.ConfirmTrig(True)
                    # active.ConfirmTrig(False)
            else:
                print(f"Coil not found: {coil.GetName()}")
    def _HandleAmplUpdate(self, coil, ampl: float):
        print(f"_HandleAmplUpdate received ampl {ampl}")
        for active_coil, active in self._active_coils.items():
            print(f"_HandleAmplUpdate received ampl {ampl} in for loop")
            if active_coil == coil:# and active.GetAmpl() == ampl:
                print(f"_HandleAmplUpdate received ampl {ampl} in if word")
                active.ConfirmAmpl(True)
            else:
                print("Active coil did not match???")
    def _CheckConfigStatus(self) -> bool:
        # DEBUG: DELETE ME
        #return True
        for active in self._active_coils.values():
            if not active.IsTrigConfirmed():
                print(f"Trig is not confirmed")
                return False
            if not active.IsAmplConfirmed():
                print(f"Amp is not confirmed, active_coils size = {len(self._active_coils)}")
                return False
        return True
    def _CheckAmplStatus(self)->bool:
        for active in self._active_coils.values():
            if not active.IsAmplConfirmed():
                print(f"Trig is not confirmed")
                return False
        return True
    def _CheckTrigStatus(self)->bool:
        for active in self._active_coils.values():
            if not active.IsTrigConfirmed():
                print(f"Amp is not confirmed, active_coils size = {len(self._active_coils)}")
                return False
        return True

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
            self.after_cancel(self._enter_state_id)
            self._enter_state_id = None
        if not self._CheckAmplStatus():
            self._RequestAmpl()
            self._enter_state_id = self.after(3000, self.EnterActive, callback)
            self._SendMsgToBox("Super Cycle: Waiting for Ampl Tx Acknowledgement")
        elif not self._CheckTrigStatus():
            self._RequestTriggerState(TriggerState.Enable)
            self._ChangeState( SuperCycleState.WAITING_FOR_TX )
            self._enter_state_id = self.after(3000, self.EnterActive, callback)
            self._SendMsgToBox("Super Cycle: Waiting for Trig Tx Acknowledgement")
        else:
            self._ChangeState( SuperCycleState.ACTIVE )
            self._SendMsgToBox("Super Cycle: Entering ACTIVE mode")
            if callback is not None:
                callback()
    def ExitActive(self):
       if self._enter_state_id is not None:
           self.after_cancel(self._enter_state_id)
           self._enter_state_id = None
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
        if coil in self._active_coils:
            return
        self._active_coils[coil] =  SuperCycleActiveCoil(ampl)
        self._RequestAmpl()
        self._sender.SendUpdateMsg(coil, BMWSubSys.AMPL, ampl)
        self._sender.SendUpdateMsg(coil, BMWSubSys.CYCL, 80)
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
       self._RequestTriggerState(TriggerState.Disable)
       self._active_coils.clear()
       self._cycle_dur.Reset()
    def GetState(self):
        return self._state
    def GetStateBeforePause(self):
        return self._state_before_pause
