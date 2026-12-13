#include "BMWData.h"

#include "BMWData.h"
#include "Client.h"
#include "ClientTypes.h"
#include <string>

// Helper func
// The return string needs to match the function call
// found in bmwData lib
RemexClient::ClientCommand CreateSetCmdString(BMW_VAR var, int val)
{
	return RemexClient::ClientCommand{std::string("setBMWValue(") + std::to_string(var) + ',' + std::to_string(val) + ')'};
}

// Helper func
// The return string needs to match the function call
// found in bmwData lib
RemexClient::ClientCommand CreateGetCmdString(BMW_VAR var)
{
	return RemexClient::ClientCommand{std::string("remexGetBMWValue(") + std::to_string(var) + ')'};
}

bool SetBMWValue(Client client, BMW_VAR var, int val)
{
	auto* cli = static_cast<RemexClient::Client*>( client );
	bool res{false};
	if( !cli ) return res;
	if( auto opt = cli->Execute<rVOID>( CreateSetCmdString(var, val) ); opt.has_value()) {
			res = true;
	}
	return res;
	
}
RemexRetVal GetBMWValue(Client client, BMW_VAR var)
{
	auto* cli = static_cast<RemexClient::Client*>( client );
	RemexRetVal res{var, false, 0};
	if( !cli ) return res;
	if( auto opt = cli->Execute<rINT32>( CreateGetCmdString(var) ); opt.has_value()) {
			res.success = true;
			res.value  = opt.value();
	}
	return res;
}



const char* stringify(BMW_VAR var)
{
	const char* str{};
	switch(var) {
		case BMW_TRIG_ARMED:     str = "BMW_TRIG_ARMED"; break;
		case BMW_SEQ_INDEX:      str = "BMW_SEQ_INDEX"; break;
		case BMW_COIL1_ID:       str = "BMW_COIL1_ID"; break;
		case BMW_COIL2_ID:       str = "BMW_COIL2_ID"; break;
		case BMW_COIL1_WAVEFORM: str = "BMW_COIL1_WAVEFORM"; break;
		case BMW_COIL2_WAVEFORM: str = "BMW_COIL2_WAVEFORM"; break;
		case BMW_COIL1_AMP:      str = "BMW_COIL1_AMP"; break;
		case BMW_COIL2_AMP:      str = "BMW_COIL2_AMP"; break;
		case BMW_COIL1_FREQ:     str = "BMW_COIL1_FREQ"; break;
		case BMW_COIL2_FREQ:     str = "BMW_COIL2_FREQ"; break;
		case BMW_PHASE:          str = "BMW_PHASE"; break;
		case BMW_PHASE_MAX:      str = "BMW_PHASE_MAX"; break;
		case BMW_PERIOD:         str = "BMW_PERIOD"; break;
		case BMW_PERIOD_MAX:     str = "BMW_PERIOD_MAX"; break;
		case BMW_CYCLE_CNT:      str = "BMW_CYCLE_CNT"; break;
		case BMW_ACTIVE:         str = "BMW_ACTIVE"; break;
		case BMW_FFB_PAUSED:     str = "BMW_FFB_PAUSED"; break;
	}
	return str;
}
