#include "Amplitude.h"
#include "Waveforms.h"
#include <algorithm>
#include "ErrorHandling.h"
using namespace BMW;


AmplitudeBounds::AmplitudeBounds(dataType lower, dataType upper, BMWUnits unit)
: units_{unit}
, lower_bound_{std::min(lower, upper)}
, upper_bound_{std::max(lower, upper)} { }

AmplitudeBounds::dataType AmplitudeBounds::ClampValue(dataType input)
{
	return std::clamp(input, lower_bound_, upper_bound_);
}

BMWUnits AmplitudeBounds::GetUnits()                const { return units_;       }
AmplitudeBounds::dataType AmplitudeBounds::GetMin() const { return lower_bound_; }
AmplitudeBounds::dataType AmplitudeBounds::GetMax() const { return upper_bound_; }

AmplitudeBounds	AmplitudeBounds::MakeRampBounds()      { return AmplitudeBounds(0.0   , 1.0   , BMWUnits::V);   }
AmplitudeBounds	AmplitudeBounds::MakeSineBounds()      { return AmplitudeBounds(-0.500, +0.500, BMWUnits::A);   }
AmplitudeBounds	AmplitudeBounds::MakeRFVernierBounds() { return AmplitudeBounds(-0.178, +0.178, BMWUnits::MeV); }

Amplitude::Amplitude(Coil* coil, Sender<BMWMsg> sender)
: BMWEpics()
, parent_{coil}
, sender_{sender}
, bounds_{AmplitudeBounds::MakeSineBounds()}
{}

Amplitude::Amplitude(Coil* coil, Sender<BMWMsg> sender, AmplitudeBounds::Types boundtype)
: Amplitude(coil, sender)
{
	SetBounds(boundtype);
}

Amplitude::Amplitude(Amplitude const& other)
: BMWEpics(other)
, sender_(other.sender_)
, bounds_(other.bounds_)
{}


void Amplitude::SetBounds(AmplitudeBounds::Types type)
{
	switch(type) {
		case AmplitudeBounds::Types::SineBounds:   SetSineBounds();   break;
		case AmplitudeBounds::Types::RampBounds:   SetRampBounds();   break;
		case AmplitudeBounds::Types::EnergyBounds: SetEnergyBounds(); break;
		default:
			std::cerr << "Unknown Amplitude Type! Defaulting to SineBounds.\n";
			SetSineBounds();
			break;
	}
	return;
}

void Amplitude::SetSineBounds()  { bounds_ = AmplitudeBounds::MakeSineBounds();      }
void Amplitude::SetRampBounds()  { bounds_ = AmplitudeBounds::MakeRampBounds();      }
void Amplitude::SetEnergyBounds(){ bounds_ = AmplitudeBounds::MakeRFVernierBounds(); }
void Amplitude::Attach(std::string_view pv) { AttachChannel(AppendPVSuffix(pv, EPIC_PV_SUFFIX).c_str()); }


void Amplitude::Update(dataType const& data)
{
	sender_.send(CreateBMWMessage(parent_, BMWMsgtype::Update, Ampl, CreateMessage(data)));
}

void Amplitude::WriteAcknowledgement(int status, dataType data)
{
	AsyncCallbackHandler(parent_, sender_, Ampl, status, data, "Write Ack: ");
}
void Amplitude::ReadAcknowledgement(int status, dataType data)
{
	AsyncCallbackHandler(parent_, sender_, Ampl, status, data, "Read Ack: ");
}
Amplitude::dataType Amplitude::Validate(dataType const& data)
{
	return bounds_.ClampValue(data);
}
