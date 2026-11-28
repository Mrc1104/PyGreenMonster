#include "Waveforms.h"
using namespace BMW;
Waveform::Waveform(Coil* coil, Sender<BMWMsg> sender)
: parent_(coil)
, sender_(sender)
, sine_(coil, sender)
, ramp_(coil, sender) {}

void Waveform::Attach(std::string_view pv)
{
	sine_.Attach(pv);	
	ramp_.Attach(pv);	
}
void Waveform::Set(WaveformType input)
{
	if( input != WaveformType::Sine && input != WaveformType::Ramp ) return;
	active_ = input;
}
bool Waveform::Broadcast()
{
	// Question:
	// Does writing a '1' to the Sine PV automatically write
	// a '0' to the Ramp PV?
	// Not sure, will toggle both
	return (sine_.Toggle(active_) and ramp_.Toggle(active_));
}

bool Waveform::SetAndBroadcast(WaveformType input)
{
	Set(input);
	return Broadcast();
}
WaveformType Waveform::Get() const { return active_; }


std::optional<int> Waveform::GetRemote()
{
	auto sine_opt = sine_.GetRemote();
	auto ramp_opt = ramp_.GetRemote();
	if( !sine_opt || !ramp_opt ) return std::nullopt;

	if( *sine_opt == *ramp_opt ) {
		const char* err_msg = "Error: Somehow sine and ramp are both active / de-active..?";
 		sender_.send(CreateBMWMessage(parent_, Error, Cycl, CreateMessage(err_msg)));
		return std::nullopt;
	}
	return (*sine_opt == 1) ?  WaveformType::Sine : WaveformType::Ramp;
}
