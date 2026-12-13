from enum import IntEnum
from typing import Union
from pathlib import Path
from types import MappingProxyType
from dataclasses import dataclass
from typing import Any, Final
import ctypes
import os
from Bindings.EpicsVar import EpicIntVar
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

class BMWDataEnum(IntEnum):
    BMW_TRIG_ARMED     = 0
    BMW_SEQ_INDEX      = 1
    BMW_COIL1_ID       = 2
    BMW_COIL2_ID       = 3
    BMW_COIL1_WAVEFORM = 4
    BMW_COIL2_WAVEFORM = 5
    BMW_COIL1_AMP      = 6
    BMW_COIL2_AMP      = 7
    BMW_COIL1_FREQ     = 8
    BMW_COIL2_FREQ     = 9
    BMW_PHASE          = 10
    BMW_PHASE_MAX      = 11
    BMW_PERIOD         = 12
    BMW_PERIOD_MAX     = 13
    BMW_CYCLE_CNT      = 14
    BMW_ACTIVE         = 15
    BMW_FFB_PAUSED     = 16

class BMWDataVar(ctypes.Structure):
    _fields_ = [("var"    , ctypes.c_int),
                ("success", ctypes.c_bool),
                ("value"  , ctypes.c_int)]
    def __repr__(self):
        return '({0}, {1}, {2})'.format(BMWDataEnum(self.var).name, self.success, self.value)

SetBMWValue = wrap_function(BMWLib, "SetBMWValue", bool  , [ctypes.c_void_p, ctypes.c_int, ctypes.c_int])
GetBMWValue = wrap_function(BMWLib, "GetBMWValue", BMWDataVar  , [ctypes.c_void_p, ctypes.c_int])

from enum import IntEnum, auto
from types import MappingProxyType
from typing import Any, Final


class TrimCard(IntEnum):
    BMOD1 = 0
    BMOD2 = auto()


class TrimChan(IntEnum):
    CHAN0 = 0
    CHAN1 = auto()
    CHAN2 = auto()
    CHAN3 = auto()


class Hall(IntEnum):
    A = 0
    C = auto()


class Modtype(IntEnum):
    BMWCoil = 0
    BMWEnergy = auto()
    BMWEmpty = auto()
class WaveForm(IntEnum):
    SINEWAVE = 0
    RAMPWAVE = 1
    UNKNOWN  = 2


_RAW_META: dict[int, dict[str, Any]] = {
    0:  {"name": "MHF1C08H", "card": TrimCard.BMOD1, "chan": TrimChan.CHAN0, "hall": Hall.A, "modtype": Modtype.BMWCoil,   "descr": "1C08 Horizontal Coil"},
    1:  {"name": "MHF1C08V", "card": TrimCard.BMOD1, "chan": TrimChan.CHAN1, "hall": Hall.A, "modtype": Modtype.BMWCoil,   "descr": "1C08 Verical Coil"},
    2:  {"name": "MHF1C10H", "card": TrimCard.BMOD1, "chan": TrimChan.CHAN2, "hall": Hall.A, "modtype": Modtype.BMWCoil,   "descr": "1C10 Horizontal Coil"},
    3:  {"name": "MHF1C10V", "card": TrimCard.BMOD1, "chan": TrimChan.CHAN3, "hall": Hall.A, "modtype": Modtype.BMWCoil,   "descr": "1C10 Verical Coil"},
    4:  {"name": "Ramp",     "card": TrimCard.BMOD2, "chan": TrimChan.CHAN0, "hall": Hall.A, "modtype": Modtype.BMWCoil,   "descr": "Hall A Ramp"},
    5:  {"name": "MHF1C02V", "card": TrimCard.BMOD2, "chan": TrimChan.CHAN1, "hall": Hall.A, "modtype": Modtype.BMWCoil,   "descr": "1C02 Horizontal Coil"},
    6:  {"name": "MHF1C03H", "card": TrimCard.BMOD2, "chan": TrimChan.CHAN2, "hall": Hall.A, "modtype": Modtype.BMWCoil,   "descr": "1C03 Verical Coil"},
    7:  {"name": "SL20EMod", "card": TrimCard.BMOD2, "chan": TrimChan.CHAN3, "hall": Hall.A, "modtype": Modtype.BMWEnergy, "descr": "Energy Modulation"},
    8:  {"name": "MHF1C08H", "card": TrimCard.BMOD1, "chan": TrimChan.CHAN0, "hall": Hall.C, "modtype": Modtype.BMWCoil,   "descr": "1C08 Horizontal Coil"},
    9:  {"name": "MHF1C08V", "card": TrimCard.BMOD1, "chan": TrimChan.CHAN1, "hall": Hall.C, "modtype": Modtype.BMWCoil,   "descr": "1C08 Verical Coil"},
    10: {"name": "MHF1C10H", "card": TrimCard.BMOD1, "chan": TrimChan.CHAN2, "hall": Hall.C, "modtype": Modtype.BMWCoil,   "descr": "1C10 Horizontal Coil"},
    11: {"name": "MHF1C10V", "card": TrimCard.BMOD1, "chan": TrimChan.CHAN3, "hall": Hall.C, "modtype": Modtype.BMWCoil,   "descr": "1C10 Verical Coil"},
    12: {"name": "Ramp",     "card": TrimCard.BMOD2, "chan": TrimChan.CHAN0, "hall": Hall.C, "modtype": Modtype.BMWCoil,   "descr": "Hall C Ramp"},
    13: {"name": "EMPTY",    "card": TrimCard.BMOD2, "chan": TrimChan.CHAN1, "hall": Hall.C, "modtype": Modtype.BMWEmpty,  "descr": "Empty"},
    14: {"name": "EMPTY",    "card": TrimCard.BMOD2, "chan": TrimChan.CHAN2, "hall": Hall.C, "modtype": Modtype.BMWEmpty,  "descr": "Empty"},
    15: {"name": "SL20EMod", "card": TrimCard.BMOD2, "chan": TrimChan.CHAN3, "hall": Hall.C, "modtype": Modtype.BMWEnergy, "descr": "Energy Modulation"},
}

META_TABLE: Final[MappingProxyType[int, MappingProxyType[str, Any]]] = MappingProxyType({
    channel_id: MappingProxyType(entry)
    for channel_id, entry in _RAW_META.items()
})

def get_meta_by_hall(
    hall: Hall,
    *,
    include_empty: bool = False,
) -> MappingProxyType[int, MappingProxyType[str, Any]]:
    """Return a read-only sub-table of channels for the given Hall."""
    return MappingProxyType({
        ch_id: info
        for ch_id, info in META_TABLE.items()
        if info["hall"] == hall
        and (include_empty or info["modtype"] != Modtype.BMWEmpty)
    })

# Pre-computed read-only index excluding BMWEmpty entries
ACTIVE_COILS_HALL: Final[MappingProxyType[Hall, MappingProxyType[int, MappingProxyType[str, Any]]]] = MappingProxyType({
    hall: get_meta_by_hall(hall, include_empty=False)
    for hall in Hall
})

class Coil:
    def __init__(self, ch_id, name, card, chan, hall, modtype, descr):
        self.id    = ch_id
        self.name  = name
        self.trim  = card
        self.chan  = chan
        self.hall  = hall
        self.mod   = modtype
        self.descr = descr

        PV    = card.name + ':' + chan.name
        self.trig_ena  = EpicIntVar(PV + ":TRIGSTATEBTN")
        self.trig_dis  = EpicIntVar(PV + ":STOPBTN")
        self.stat      = EpicIntVar(PV + ":WAVESTATE")
        self.ampl      = EpicIntVar(PV + ":AMPLITUDE")
        self.freq      = EpicIntVar(PV + ":FREQUENCY")
        self.cycl      = EpicIntVar(PV + ":RCINPUT")
        self.sine      = EpicIntVar(PV + ":SINEWAVE")
        self.ramp      = EpicIntVar(PV + ":RAMPWAVE")


    def EnableTrig(self):
        return self.trig_ena.SetVal(1)
    def DisableTrig(self):
        return self.trig_dis.SetVal(1)
    def SetSine(self):
        return self.sine.SetVal(1)
    def SetRamp(self):
        return self.Ramp.SetVal(1)
    def SetDefaultWave(self):
        if self.name == "Ramp":
            return SetRamp()
        else:
            return SetSine()

    def SetAmplitude(self, val):
        return self.ampl.SetVal(val)
    def SetFrequency(self, val):
        return self.freq.SetVal(val)
    def SetCycles(self, val):
        return self.cycl.SetVal(val)

    def CheckStatus(self):
        return self.status.GetVal(1)
    def CheckWave(self):
        s_flag, s_val = self.sine.GetVal()
        if(s_flag and s_val == 1):
            return s_flag, WaveForm.SINEWAVE
        r_flag, r_val = self.sine.GetVal()
        if(r_flag and r_val == 1):
            return s_flag, WaveForm.RAMPWAVE
        return False, WaveForm.UNKNOWN

    def GetAmplitude(self, val):
        return self.ampl.GetVal()
    def GetFrequency(self, val):
        return self.freq.GetVal()
    def GetCycles(self, val):
        return self.cycles.GetVal()




