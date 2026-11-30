#pragma once
#include <cstddef>
#include "Waveforms.h"
#include "Status.h"
#include "TriggerState.h"
#include "MetaData.h"
extern "C"
{
	typedef void* BMWCoilObj;
	BMWCoilObj CreateListOfHallACoils(std::size_t* items);
	void DestroyListOfCoils(BMWCoilObj coils, std::size_t items);
	std::size_t GetCoilMemSize();

	const char* GetCoilName(BMWCoilObj coil);
	int GetCoilId(BMWCoilObj coil);
	Modtype GetModType(BMWCoilObj coil);

	void BeamModStartup();
	// bool EnableBeamMod();
	// jbool DisableBeamMod();
	// bool isBeamModEnabled();

};

