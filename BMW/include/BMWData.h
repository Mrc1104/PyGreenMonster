#pragma once
#include "RemexCAPI.h"
extern "C" {
	// Taken from bmwData lib
	typedef enum BMW_VAR
	{
		BMW_TRIG_ARMED = 0,
		BMW_SEQ_INDEX,
		BMW_COIL1_ID,
		BMW_COIL2_ID,
		BMW_COIL1_WAVEFORM,
		BMW_COIL2_WAVEFORM,
		BMW_COIL1_AMP,
		BMW_COIL2_AMP,
		BMW_COIL1_FREQ,
		BMW_COIL2_FREQ,
		BMW_PHASE,
		BMW_PHASE_MAX,
		BMW_PERIOD,
		BMW_PERIOD_MAX,
		BMW_CYCLE_CNT,
		BMW_ACTIVE,
		BMW_FFB_PAUSED,
	} BMW_VAR;
	const char* stringify(BMW_VAR var);

	struct RemexRetVal
	{
		BMW_VAR var;
		bool success;
		int  value;

	};
	bool SetBMWValue(Client client, BMW_VAR var, int val);
	struct RemexRetVal GetBMWValue(Client client, BMW_VAR var);
};
