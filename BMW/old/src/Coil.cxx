#include "Coil.h"
using namespace BMW;

// BMW::Coil::CoilState GetState()       const { return coil_state_; }
WaveformType BMW::Coil::GetWaveform() const { return wf_type_;    }
Coil::freqType Coil::GetFreq()         const { return freq_.Get(); }
Coil::amplType Coil::GetAmpl()         const { return ampl_.Get(); }


void Coil::SetWaveform(WaveformType waveform)
{
	// Write to the EPICS call
}
// void Coil::SetFreq() {}
// void Coil::SetAmpl() {}

