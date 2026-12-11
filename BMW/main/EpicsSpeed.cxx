#include "QwEpicHandler.h"
#include "TriggerState.h"
#include "Status.h"
#include "MetaData.h"
#include "Amplitude.h"
#include <iostream>
#include <thread>
#include <chrono>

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



using namespace BMW;
int main()
{

	auto& epic = EpicHandler::Instance();
	auto& meta = MetaData::Instance();
	std::string name{};
	for( auto& m : meta.GetHallA() ) {
		name = m.GetPV();
		break;
	}
	std::string enable_btn  = name + std::string(TrigStateTraits<TrigState::BMWEnable>::EPIC_PV_SUFFIX);
	std::string disable_btn = name + std::string(TrigStateTraits<TrigState::BMWDisable>::EPIC_PV_SUFFIX);
	auto* enable_trig  = epic.ConnectChannel( enable_btn.c_str() );
	auto* disable_trig = epic.ConnectChannel(disable_btn.c_str() );

	std::string status_btn  = name + std::string(State::EPIC_PV_SUFFIX);
	auto* status       = epic.ConnectChannel(status_btn.c_str());

	std::this_thread::sleep_for(std::chrono::seconds(1));

	if(status->GetAsync<int>().get() == Trigger) {
		disable_trig->PutAsync<int>( 1 );
	}
		
	for( int i = 0; i < 5; i++ ) { std::cout << i << "\n\t";
		std::this_thread::sleep_for(std::chrono::seconds(2));
		std::cout << "Enabling:\n\t";
		{
			auto start = std::chrono::high_resolution_clock::now();
			enable_trig->PutAsync<int>( 1 );
			std::cout << "State is now: " << stringify(convertToStatus(status->GetAsync<int>().get())) << '\n';
    		auto end = std::chrono::high_resolution_clock::now();
    		auto dur = std::chrono::duration_cast<std::chrono::microseconds>( end - start ).count();
			std::cout << "Duration = " << dur << " [us]\n";
		}
		std::this_thread::sleep_for(std::chrono::seconds(2));
		std::cout << "Disabling:\n\t";
		{
			auto start = std::chrono::high_resolution_clock::now();
			disable_trig->PutAsync<int>( 1 );
			std::cout << "State is now: " << stringify(convertToStatus(status->GetAsync<int>().get())) << '\n';
    		auto end = std::chrono::high_resolution_clock::now();
    		auto dur = std::chrono::duration_cast<std::chrono::microseconds>( end - start ).count();
			std::cout << "Duration = " << dur << " [us]\n";
		}
	}
	{
		std::cout << "\n\n";
		std::cout << "########################################\n";
		std::cout << "### Starting write and register test ###\n";
		std::cout << "########################################\n";
		std::this_thread::sleep_for(std::chrono::seconds(5));
		auto prev_state = status->GetAsync<int>().get();
		for( int i = 0; i < 5; i++ ) {
			std::cout << i << "\n\t";
			{
				std::cout << "Was: " << stringify(convertToStatus(prev_state)) << '\n';
				auto start = std::chrono::high_resolution_clock::now();
				if( prev_state == Config) {
					enable_trig->PutAsync<int>( 1 );
					while(status->GetAsync<int>().get() == Config);
					prev_state = Trigger;
				} else {
					disable_trig->PutAsync<int>( 1 );
					while(status->GetAsync<int>().get() != Config);
					prev_state = Config;
				}
				auto end = std::chrono::high_resolution_clock::now();
				std::cout << "\tNow: " << stringify(convertToStatus(prev_state)) << '\n';
				auto dur = std::chrono::duration_cast<std::chrono::milliseconds>( end - start ).count();
				std::cout << "\tDuration = " << dur << " [ms]\n";
			}
		}
	}

	{
		epics_var<int> epic_var_enable(enable_btn);
		epics_var<int> epic_var_disable(disable_btn);
		epics_var<int> epic_var_state(status_btn);


		std::cout << "\n\n";
		std::cout << "########################################\n";
		std::cout << "### Starting caput and caget test    ###\n";
		std::cout << "########################################\n";
		std::this_thread::sleep_for(std::chrono::seconds(3));
		auto prev_state = epic_var_state.GetRemote();
		for( int i = 0; i < 5; i++ ) {
			std::cout << i << "\n\t";
			{
				std::cout << "Was: " << stringify(convertToStatus(prev_state)) << '\n';
				auto start = std::chrono::high_resolution_clock::now();
				if( prev_state == Config) {
					epic_var_enable.PutRemote( 1 );
					while(epic_var_state.GetRemote() == Config);
					prev_state = Trigger;
				} else {
					epic_var_disable.PutRemote( 1 );
					while(epic_var_state.GetRemote() != Config);
					prev_state = Config;
				}
				auto end = std::chrono::high_resolution_clock::now();
				std::cout << "\tNow: " << stringify(convertToStatus(prev_state)) << '\n';
				auto dur = std::chrono::duration_cast<std::chrono::milliseconds>( end - start ).count();
				std::cout << "\tDuration = " << dur << " [ms]\n";
			}
		}
		epic_var_disable.PutRemote(1);
	}
	
	std::string ampl_btn = name + std::string(Amplitude::EPIC_PV_SUFFIX);
	auto* ampl = epic.ConnectChannel(ampl_btn.c_str());
	double vals[] = {0.1, 0.2, 0.3, 0.4, 0.5};
	disable_trig->PutAsync<int>(1);
	{
		std::cout << "\n\n";
		std::cout << "########################################\n";
		std::cout << "###     Starting Amplitude Test      ###\n";
		std::cout << "########################################\n";
		std::this_thread::sleep_for(std::chrono::seconds(3));
		auto prev_ampl = ampl->GetAsync<double>().get();
		for( int i = 0; i < 5; i++ ) {
			std::cout << i << "\n\t";
			{
				std::cout << "Was: " << prev_ampl << '\n';
				auto start = std::chrono::high_resolution_clock::now();
				ampl->PutAsync(vals[i]);
				while( std::abs(ampl->GetAsync<double>().get() - prev_ampl) > 1e-6 );
				prev_ampl = vals[i];
				auto end = std::chrono::high_resolution_clock::now();
				std::cout << "\tNow: " << prev_ampl << '\n';
				auto dur = std::chrono::duration_cast<std::chrono::milliseconds>( end - start ).count();
				std::cout << "\tDuration = " << dur << " [ms]\n";
			}
		}

	}

}
