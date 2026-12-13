#include "EpicsVar.h"
#include <iostream>

EpicVar CreateIntEpicVar(const char* name)
{
  return MakeEpicVar<int>(name);
}

void DestroyIntEpicVar(EpicVar var)
{
  DeleteEpicVar<int>(var);
}

bool SetIntValue(EpicVar var, int val)
{
  using varType = epics_var<int>*;
  if( !var ) return false;
  auto* p = static_cast<varType>( var );
  return p->PutRemote(val);
}

bool GetIntValue(EpicVar var, int* val)
{
  using varType = epics_var<int>*;
  if( !var || !val ) return false;
  auto* p = static_cast<varType>( var );
  return p->GetRemote(*val);
}
