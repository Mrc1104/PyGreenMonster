#include "TriggerState.h"

using namespace BMW;
TriggerState::TriggerState(Coil* coil, Sender<BMWMsg> sender)
: parent_(coil)
, sender_(sender)
, enable_btn_(coil , sender)
, disable_btn_(coil, sender)
{}


TriggerState::TriggerState(TriggerState const& other)
: enable_btn_(other.enable_btn_)
, disable_btn_(other.disable_btn_)
{ }


void TriggerState::Attach(std::string_view pv)
{
	enable_btn_.Attach(pv);	
	disable_btn_.Attach(pv);	
}
void TriggerState::Broadcast(TrigState const& state)
{
	// Question:
	// Does writing a '1' to the enable PV automatically write
	// a '0' to the disable PV?
	// Not sure, will toggle both
	switch(state) {
		case TrigState::BMWEnable:
			Enable();
			break;
		case TrigState::BMWDisable:
			Disable();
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
	enable_btn_.GetRemote();
	disable_btn_.GetRemote();
}

void TriggerState::Enable()
{
	// Writing a 1 to STARTBTN 
	// writes a 0 to STOPBTN
	enable_btn_.Enable();
}

void TriggerState::Disable()
{
	// Writing a 1 to STOPBTN 
	// writes a 0 to startBTN
	disable_btn_.Enable();
}

