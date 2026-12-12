from enum import IntEnum
from typing import Union
from pathlib import Path
import ctypes
import os
import Bindings.ThQueue as Msg
_dir = Path(__file__).parent.resolve()
_lib_name = "libBMW.so"
BMWLib = ctypes.CDLL(str(_dir / _lib_name))

# https://dbader.org/blog/python-ctypes-tutorial-part-2
def wrap_function(lib, funcname, restype, argtypes):
    """Simplify wrapping ctypes functions"""
    func = lib.__getattr__(funcname)
    func.restype = restype
    func.argtypes = argtypes
    return func

class OpaquePointer(ctypes.c_void_p):
    pass

class WaveformType(IntEnum):
    Sine   = 0
    Ramp   = 1
class TriggerState(IntEnum):
    Enable  = 0
    Disable = 1
class CoilStatus(IntEnum):
    OFF     = 0
    CONFIG  = 1
    TRIGGER = 2
    TEST    = 3
    UNKNOWN = 4
class CoilType(IntEnum):
    Coil   = 0
    Energy = 1
    Empty  = 2
class BMWMsgType(IntEnum):
    REQUEST = 0
    COMMAND = 1
    UPDATE  = 2
    ERROR   = 3
    ACK     = 4
class BMWSubSys(IntEnum):
    FREQ = 0
    AMPL = 1
    CYCL = 2
    WAVE = 3
    TRIG = 4
    STAT = 5
    ERRO = 6

class BMWUnits(IntEnum):
    V   = 0
    A   = 1
    MeV = 2
    Hz  = 3
    UNITLESS=4
    @property
    def name(self):
        if self is BMWUnits.UNITLESS:
            return ""
        return f"[{super().name}]"
WAVE_TO_UNIT_DICT: dict[WaveformType,BMWUnits] = {
        WaveformType.Sine: BMWUnits.A,
        WaveformType.Ramp: BMWUnits.V
}

class BMWDataEnum(IntEnum):
	BMW_TRIG_ARMED     = 0
	BMW_SEQ_INDEX      = 1
	BMW_CLEAN          = 2
	BMW_COIL1_ID       = 3
	BMW_COIL2_ID       = 4
	BMW_COIL1_WAVEFORM = 5
	BMW_COIL2_WAVEFORM = 6
	BMW_COIL1_AMP      = 7
	BMW_COIL2_AMP      = 8
	BMW_FREQ           = 9
	BMW_PHASE          = 10
	BMW_PERIOD         = 11
	BMW_PHASE_NUM      = 12
	BMW_PHASE_CNT      = 13
	BMW_CYCLE_CNT      = 14
	BMW_CYCLE_NUM      = 15
	BMW_FFB_ENABLE     = 16

class BMWDataVar(ctypes.Structure):
    _fields_ = [("var"    , ctypes.c_int),
                ("success", ctypes.c_bool),
                ("value"  , ctypes.c_int)]
    def __repr__(self):
        return '({0}, {1}, {2})'.format(BMWDataEnum(self.var).name, self.success, self.value)

SetBMWValue = wrap_function(BMWLib, "SetBMWValue", BMWDataVar  , [ctypes.c_void_p, ctypes.c_int, ctypes.c_int])
GetBMWValue = wrap_function(BMWLib, "GetBMWValue", BMWDataVar  , [ctypes.c_void_p, ctypes.c_int])

class BMWMsg(ctypes.Structure):
    _fields_ = [("coil"    , ctypes.c_void_p),
                ("msg_type", ctypes.c_int),
                ("msg_sys" , ctypes.c_int),
                ("content" , Msg.Message)]
CreateListOfCoils = wrap_function(BMWLib, "CreateListOfHallACoils", OpaquePointer  , [ctypes.POINTER(ctypes.c_size_t)])
DeleteListOfCoils = wrap_function(BMWLib, "DestroyListOfCoils"    , None           , [OpaquePointer, ctypes.c_size_t] )
GetCoilMemSize    = wrap_function(BMWLib, "GetCoilMemSize"        , ctypes.c_size_t, None                             )

GetCoilName       = wrap_function(BMWLib, "GetCoilName"           , ctypes.c_char_p, [OpaquePointer]                  )
GetCoilId         = wrap_function(BMWLib, "GetCoilId"             , ctypes.c_int   , [OpaquePointer]                  )
GetCoilType       = wrap_function(BMWLib, "GetModType"            , ctypes.c_int   , [OpaquePointer]                  )

#EnableBeamMod     = wrap_function(BMWLib, "EnableBeamMod"         , ctypes.c_bool  , None                             )
#DisableBeamMod    = wrap_function(BMWLib, "DisableBeamMod"        , ctypes.c_bool  , None                             )
#IsBeamModEnabled  = wrap_function(BMWLib, "isBeamModEnabled"      , ctypes.c_bool  , None                             )

BeamModStartup    = wrap_function(BMWLib, "BeamModStartup"        , ctypes.c_bool  , None                             )
BeamModShutdown   = wrap_function(BMWLib, "BMWShutdown"           , None           , None                             )

GetReceiver       = wrap_function(BMWLib, "GetBMWReceiver"        , OpaquePointer  , None                             )
GetSender         = wrap_function(BMWLib, "GetBMWSender"          , OpaquePointer  , None                             )
CheckForMsg       = wrap_function(BMWLib, "CheckForMsg"           , ctypes.c_bool  , [OpaquePointer, ctypes.POINTER(BMWMsg)])
SendMsg           = wrap_function(BMWLib, "SendMsg"               , None           , [OpaquePointer, ctypes.POINTER(BMWMsg)])
CreateMsg         = wrap_function(BMWLib, "CreateBMWMessage"      , BMWMsg         , [ctypes.c_void_p, ctypes.c_int, ctypes.c_int, Msg.Message])
DeleteMsg         = wrap_function(BMWLib, "DeleteBMWMessage"      , None           , [ctypes.POINTER(BMWMsg)]         )
PrintMsg_          = wrap_function(BMWLib, "PrintBMWMsg"           , None           , [ctypes.POINTER(BMWMsg)]         )


class BMWMsgSender(OpaquePointer):
    def __init__(self):
        self._sender = GetSender()
    def _Send(self, msg: BMWMsg):
        SendMsg(self._sender, ctypes.byref(msg))
        return
    def _CreateMsgPayload(self, val):
        match val:
            case int():
                payload = Msg.CreateIntMsg(val)
            case float():
                payload = Msg.CreateDblMsg(val)
            case str():
                payload = Msg.CreateStrMsg(val.encode('utf-8'))
            case bytes():
                payload = Msg.CreateStrMsg(val)
            case _:
                raise TypeError(f"Unsupported payload type for SendRequestMsg: {type(val).__name__}")
        return payload
    def SendRequestMsg(self, coil : BMWCoils, subsys : bmw.BMWSubSys, val):
        self._Send( CreateMsg(coil, BMWMsgType.REQUEST, subsys, self._CreateMsgPayload(val)) )
    def SendCommandMsg(self, coil : BMWCoils, subsys : bmw.BMWSubSys, val):
        self._Send( CreateMsg(coil, BMWMsgType.COMMAND, subsys, self._CreateMsgPayload(val)) )
    def SendUpdateMsg(self, coil : BMWCoils, subsys : bmw.BMWSubSys, val):
        self._Send( CreateMsg(coil, BMWMsgType.UPDATE, subsys, self._CreateMsgPayload(val)) )
        
class BMWMsgReceiver(OpaquePointer):
    def __init__(self):
        self._receiver = GetReceiver()
    def CheckForMsg(self) -> BMWMsg | None:
        msg = BMWMsg()
        if CheckForMsg(self._receiver, ctypes.byref(msg)):
            return msg
        return None
    def PrintMsg(self, msg : BMWMsg):
        PrintMsg_(ctypes.byref(msg))
    def ParseMsg(self, msg : BMWMsg) -> tuple[int | None, BMWMsgType, BMWSubSys, int | float | str]:
        msg_coil = msg.coil
        msg_type = BMWMsgType(msg.msg_type)
        msg_sys  = BMWSubSys(msg.msg_sys)
        content  = Msg.ParseMsg(msg.content)
        return msg_coil, msg_type, msg_sys, content
    def FormatParsedMsg(self, coil: int | None, msg_type: BMWMsgType, msg_sys: BMWSubSys, content: int | float | str):
        coil_name = "None" if coil == None else GetCoilName(coil).decode("utf-8")
        msg_sys = BMWSubSys(msg_sys)
        if msg_sys == BMWSubSys.TRIG:
            content = TriggerState(content).name
        elif msg_sys == BMWSubSys.STAT:
            content = CoilStatus(content).name
        return f"{coil_name}, type: {msg_type.name}, sys: {msg_sys.name}, content: {content}"



def SendExampleMsg(self):
   for coil in self.CoilManager:
       self.sender.Send(bmw.CreateMsg(coil, bmw.BMWMsgType(0), bmw.BMWSubSys(0), Msg.CreateDblMsg(0.0)))
       break

class BMWCoils:
    def __init__(self, ptr):
        self.obj    = ptr;
        self.name   = GetCoilName(self).decode("utf-8")
        self.id     = GetCoilId(self)
        self.type   = CoilType(GetCoilType(self))

    @property
    def _as_parameter_(self) -> int:
        """Allows passing a BMWCoil instance directly to ctypes functions."""
        return self.obj
    def __hash__(self) -> int:
        # Dict key hashing scheme
        return self.id

    def __eq__(self, other: object) -> bool:
        # Dict key equality scheme
        if isinstance(other, BMWCoils):
            return self.obj == other.obj
        if isinstance(other, ctypes.c_void_p):
            return self.obj == other.value
        if other is None or isinstance(other, int):
            return self.obj == other
        return NotImplemented

    def GetStatus(self) -> CoilStatus:
        return CoilStatus(GetCoilStatus(self))
    def GetName(self):
        return self.name
    def GetId(self):
        return self.id
    def GetType(self):
        return self.type

    def SetAmplitude(self, val : float) -> bool:
        return SetCoilAmplitude(self, val)
    def SetWaveType(self, val : WaveformType) -> bool:
        return SetCoilWaveType(self, val)
    def SetFrequency(self, val : float) -> bool:
        return SetCoilFrequency(self, val)
    def SetPeriods(self, val : int) -> bool:
        return SetCoilCycles(self, val)
    def EnableTrigger(self, val : TriggerState) -> bool:
        return SetCoilTrigger(self, val)

class BeamModCoils:
    def __init__(self):
        self._ncoils = ctypes.c_size_t(0)
        self._base_addr = None
        self._base_addr  = CreateListOfCoils(ctypes.byref(self._ncoils))
        if not self._base_addr:
            raise MemoryError(f"{_lib_name} could not allocate coil array!")
        self._nbytes = GetCoilMemSize()
        self._coils  = self.__GetCoilArrayFromBase(self._base_addr, self._nbytes, self._ncoils.value)
    def __del__(self):
        self.Close()

    def Close(self):
        if not self._base_addr:
            return
        DeleteListOfCoils(self._base_addr, self._ncoils)
        self._base_addr = None
        self._ncoils = 0

    def __GetCoilArrayFromBase(self, _base_addr, mem_size, count):
        return [
            BMWCoils(_base_addr.value + (i * mem_size))
            for i in range(count)
        ]
    def __iter__(self):
        return iter(self._coils)
