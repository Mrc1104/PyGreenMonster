#include "TriggerState.h"

using namespace BMW;
TriggerState::TriggerState(Coil* coil, Sender<BMWMsg> sender)
: parent_(coil)
, sender_(sender)
, enable_(coil , sender)
, disable_(coil, sender)
{}


TriggerState::TriggerState(TriggerState const& other)
: enable_(other.enable_)
, disable_(other.disable_)
{ }


void TriggerState::Attach(std::string_view pv)
{
	enable_.Attach(pv);	
	disable_.Attach(pv);	
}
void TriggerState::Broadcast(TrigState const& state)
{
	// Question:
	// Does writing a '1' to the enable PV automatically write
	// a '0' to the disable PV?
	// Not sure, will toggle both
	switch(state) {
		case TrigState::BMWEnable:
			enable_.Enable();
			disable_.Disable();
			break;
		case TrigState::BMWDisable:
			disable_.Enable();
			enable_.Disable();
			break;
		default:
 			sender_.send(
					CreateBMWMessage(parent_, Error, Trig, CreateMessage("Unknown Trigger State Requested"))
			);
			break;
	}
}

void TriggerState::GetRemote()
{
	enable_.GetRemote();
	disable_.GetRemote();
}
