#include "TriggerState.h"

using namespace BMW;
TriggerState::TriggerState(Coil* coil, Sender<BMWMsg> sender)
: enable_(coil , sender)
, disable_(coil, sender)
, active_(TrigState::BMWDisable)
{}


TriggerState::TriggerState(TriggerState const& other)
: enable_(other.enable_)
, disable_(other.disable_)
, active_(other.active_)
{ }


void TriggerState::Attach(std::string_view pv)
{
	enable_.Attach(pv);	
	disable_.Attach(pv);	
}
void TriggerState::Set(TrigState input)
{
	if( input != TrigState::BMWEnable && input != TrigState::BMWDisable)
		return;
	active_ = input;
}
bool TriggerState::Broadcast()
{
	// Question:
	// Does writing a '1' to the enable PV automatically write
	// a '0' to the disable PV?
	// Not sure, will toggle both
	return (enable_.Toggle(active_) and disable_.Toggle(active_));
}

bool TriggerState::SetAndBroadcast(TrigState input)
{
	Set(input);
	return Broadcast();
}
TrigState TriggerState::Get() const { return active_; }
