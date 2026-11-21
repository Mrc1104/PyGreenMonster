#include "c_api.h"
#include "Coil.h"
#include "MetaData.h"
#include "GlobalEnable.h"
#include "Manager.h"
#include <new>
#include <thread>
#include <chrono>
#include <cstdlib>
#include <iostream>

BMWCoilObj CreateListOfHallACoils(std::size_t* items)
{
	using namespace BMW;
	return Manager::Instance().GetListofCoils(*items);
}
void DestroyListOfCoils(BMWCoilObj coil, std::size_t items)
{
	return;
}

std::size_t GetCoilMemSize()
{
	using namespace BMW;
	return sizeof(Coil);
}

bool SetBMWAmplitude(BMWCoilObj coil, double input)
{
	using namespace BMW;
	auto ptr = static_cast<Coil*>(coil);
	return ptr->SetAmplitude(input);
}
bool SetBMWWave(BMWCoilObj coil, WaveformType const input)
{
	using namespace BMW;
	auto ptr = static_cast<Coil*>(coil);
	return ptr->SetWave(input);
}
bool SetBMWFrequency(BMWCoilObj coil, double const input)
{
	using namespace BMW;
	auto ptr = static_cast<Coil*>(coil);
	return ptr->SetFrequency(input);
}
bool SetBMWCycles(BMWCoilObj coil, int const input)
{
	using namespace BMW;
	auto ptr = static_cast<Coil*>(coil);
	return ptr->SetCycles(input);
}

bool SetBMWTrigger(BMWCoilObj coil, TrigState const input)
{
	using namespace BMW;
	auto ptr = static_cast<Coil*>(coil);
	return ptr->SetTriggerState(input);
}


const char* GetCoilName(BMWCoilObj coil)
{
	using namespace BMW;
	auto ptr = static_cast<Coil*>(coil);
	return ptr->GetName();
}
int GetCoilId(BMWCoilObj coil)
{
	using namespace BMW;
	auto ptr = static_cast<Coil*>(coil);
	return ptr->GetID();
}
Status GetStatus(BMWCoilObj coil)
{
	using namespace BMW;
	auto ptr = static_cast<Coil*>(coil);
	return ptr->GetStatus();
}


Modtype GetModType(BMWCoilObj coil)
{
	using namespace BMW;
	auto ptr = static_cast<Coil*>(coil);
	return ptr->GetModType();
}
/*
bool EnableBeamMod()
{
	using namespace BMW;
	return MasterSwitch::Instance().Enable();
}
bool DisableBeamMod()
{
	using namespace BMW;
	return MasterSwitch::Instance().Disable();
}
bool isBeamModEnabled()
{
	using namespace BMW;
	return MasterSwitch::Instance().isEnabled();
}
*/
void BeamModStartup()
{
	// This routine makes sure that the Global switch
	// is instantiated. It waits for a set time and then
	// attempts to read the value
	using namespace BMW;
	auto& manager       = Manager::Instance();
	return;
}
