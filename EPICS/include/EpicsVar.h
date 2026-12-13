#ifndef __EPICS_PAYLOAD_H__
#define __EPICS_PAYLOAD_H__
#include <type_traits>
#include <string>
#include <iostream>
#include "cadef.h"

template <typename...>
struct make_void {
      using type = void;
};

template <typename... Ts>
using void_t = typename make_void<Ts...>::type;

template<typename T>
struct EpicsTypeTraits;

template<>
struct EpicsTypeTraits<double> {
    static constexpr ::chtype dbr_type = DBR_DOUBLE;
    using epics_type = dbr_double_t; // 64 bit
};

template<>
struct EpicsTypeTraits<int> {
    static constexpr ::chtype dbr_type = DBR_LONG;
    using epics_type = dbr_long_t; // 32 bit
};
template<typename T, typename = void>
struct is_epic_supported : std::false_type{};

template<typename T>
struct is_epic_supported<T, void_t<typename EpicsTypeTraits<T>::epics_type>> : std::true_type{};

template<typename T>
class epics_var
{
  static_assert(is_epic_supported<T>::value, "epics_var<T> is limited to supported types");

  ::chid id;
  std::string name;
  bool check_epics_status(int status);
  int submit();
public:
  explicit epics_var(std::string pv);
  bool GetRemote(T& val);
  T GetRemote();
  bool PutRemote(T val);
};

extern "C"
{
  typedef void* EpicVar;
  EpicVar CreateIntEpicVar(const char* name);
  void DestroyIntEpicVar(EpicVar var);
  bool SetIntValue(EpicVar var, int val);
  bool GetIntValue(EpicVar var, int* val);
};

template<typename T>
EpicVar MakeEpicVar(const char* name)
{
  epics_var<int>* var = nullptr;
  try {
    auto* var =  new epics_var<int>(std::string{name});
  } catch(...) {
    std::cerr << "Failed to create an Epics Var!\n";
    var = nullptr;
  }
  return var;
}

template<typename T>
void DeleteEpicVar(EpicVar var)
{
  using varType = epics_var<T>*;
  if(!var) return;
  delete static_cast<varType>( var );
  var = nullptr;
  return;
}

template<typename T>
epics_var<T>::epics_var(std::string pv) : name(std::move(pv)) 
{
  ::ca_search_and_connect(name.c_str(), &id, nullptr, nullptr);
  if( !check_epics_status(submit()) ) throw;
}

template<typename T>
int epics_var<T>::submit() { return ::ca_pend_io(10); }

template<typename T>
bool epics_var<T>::check_epics_status(int status)
{
  if( status != ECA_NORMAL ) {
    :: ca_message(status);
    return false;
  }
  return true;
}

template<typename T>
bool epics_var<T>::GetRemote(T& val)
{

  constexpr auto dbr_type = EpicsTypeTraits<T>::dbr_type;
  if( !check_epics_status(::ca_get(dbr_type, id, &val)) ) {
    return false;
  }
  if( !check_epics_status(submit()) ) {
    return false;
  }
  return true;
}

template<typename T>
T epics_var<T>::GetRemote()
{
  constexpr auto dbr_type = EpicsTypeTraits<T>::dbr_type;
  T tmp;
  if( !check_epics_status(::ca_get(dbr_type, id, &tmp)) ) {
    return T{};
  }
  if( !check_epics_status(submit()) ) {
    return T{};
  }
  return tmp;
}

template<typename T>
bool epics_var<T>::PutRemote(T val)
{
  constexpr auto dbr_type = EpicsTypeTraits<T>::dbr_type;
  if( !check_epics_status(::ca_put(dbr_type, id, &val)) ) {
    return false; 
  }
  if( !check_epics_status(submit()) ) {
    return false; 
  }
  return true;
}

#endif
