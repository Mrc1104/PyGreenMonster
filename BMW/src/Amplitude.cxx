#include "Amplitude.h"
#include "Waveforms.h"
#include <algorithm>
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
, value_{bounds_.GetMin()}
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
, value_{other.value_.Load()}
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
void Amplitude::Set(dataType input)         { value_.Store( bounds_.ClampValue(input) ); }
bool Amplitude::Broadcast()
{
	if(!GetChannel()) {
		return false;
	}
	auto fut = GetChannel()->PutAsync(value_.Load());
	try {
		fut.get();
	} catch(std::runtime_error const& e) {
		std::string err_msg = "Error Setting Amplitude: "  + std::string( e.what() );
		sender_.send(CreateBMWMessage(parent_, Error, Ampl, CreateMessage(err_msg.c_str())));
		return false;
	}
	// TODO: Send to Remex
	return true;
}

bool Amplitude::SetAndBroadcast(dataType input)
{
	Set(input);
	return Broadcast();
}

Amplitude::dataType Amplitude::Get() const { return value_.Load(); }
std::optional<Amplitude::dataType> Amplitude::GetRemote()
{
	if(!GetChannel()) return std::nullopt;
	try {
		auto fut = GetChannel()->GetAsync<int>();
		return std::optional<int>{fut.get()};
	} catch(std::runtime_error const& e) {
		std::string err_msg = "Error Reading Amplitude: "  + std::string( e.what() );
		sender_.send(CreateBMWMessage(parent_, Error, Ampl, CreateMessage(err_msg.c_str())));
		return std::nullopt;
	}
}

void Amplitude::Update(dataType const& data)
{
	value_.Store(data);
	sender_.send(CreateBMWMessage(parent_, BMWMsgtype::Update, Ampl, CreateMessage(data)));
}
