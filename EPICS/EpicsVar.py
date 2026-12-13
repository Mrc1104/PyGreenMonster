from pathlib import Path
from ctypes import *
import os
import tkinter as tk
from enum import IntEnum

_dir = Path(__file__).parent.resolve()
_lib_name = "libEpicsVars.so"
_lib = CDLL(str(_dir / _lib_name))


# https://dbader.org/blog/python-ctypes-tutorial-part-2
def wrap_function(lib, funcname, restype, argtypes):
  """Simplify wrapping ctypes functions"""
  func = lib.__getattr__(funcname)
  func.restype = restype
  func.argtypes = argtypes
  return func

_CreateIntEpicVar = wrap_function(_lib, "CreateIntEpicVar" , c_void_p, [c_char_p])
_DestroyIntEpicVar= wrap_function(_lib, "DestroyIntEpicVar", None    , [c_void_p])
_SetIntValue      = wrap_function(_lib, "SetIntValue"      , c_bool  , [c_void_p, c_int])
_GetIntValue      = wrap_function(_lib, "GetIntValue"      , c_bool  , [c_void_p, POINTER(c_int)])


class EpicIntVar:
  def __init__(self, pv: str):
    self.name = pv
    self.obj  = _CreateIntEpicVar(pv.encode('utf-8'))

  def __del__(self):
    _DestroyIntEpicVar(self.obj)

  def GetVal(self):
    value = 0
    success = _GetIntValue(self.obj, byref(value))
    return success, value

  def SetVal(self, value: int):
    return _SetIntValue(self.obj, value)
