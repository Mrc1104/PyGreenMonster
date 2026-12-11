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

void Waveform::Broadcast(WaveformType const& wave)
{
	// Question:
	// Does writing a '1' to the Sine PV automatically write
	// a '0' to the Ramp PV?
	// Not sure, will toggle both
	switch(wave) {
		case WaveformType::Sine:
			Enable();
			break;
		case WaveformType::Ramp:
			// Disable();
 			sender_.send(
					CreateBMWMessage(parent_, Error, Wave, CreateMessage("adaq1 cannot enable Ramp waveform"))
			);
			break;
		default:
 			sender_.send(
					CreateBMWMessage(parent_, Error, Wave, CreateMessage("Unknown Wave Type provided"))
			);
			break;
	}
}

void Waveform::GetRemote()
{
	sine_.GetRemote();
	ramp_.GetRemote();
}

void Waveform::Enable()
{
	sine_.Enable();
	// ramp_.Disable();
}
void Waveform::Disable()
{
	ramp_.Enable();
	// sine_.Disable();
}
