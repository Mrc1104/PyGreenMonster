#include "Coil.h"

using namespace BMW;

Coil::Coil(Meta const& meta, Sender<BMWMsg> sender)
: meta_(meta)
, sender_(sender)
// , state_(this , sender)
, wave_(this  , sender)
, ampl_(this  , sender)
, cycles_(this, sender)
, freq_(this  , sender)
// , trig_(this  , sender)
, trig_state_(this, sender)
{
	auto pv = meta_.GetPV();
	// state_.Attach(pv);
	wave_.Attach(pv);
	ampl_.Attach(pv);
	cycles_.Attach(pv);
	freq_.Attach(pv);
	// trig_.Attach(pv);
	trig_state_.Attach(pv);
	if(isEnergyModulator()) {
		ampl_.SetEnergyBounds();
	}
}
Coil::~Coil()
{
	std::cout << "~Coil Called\n";
}

bool Coil::isEnergyModulator() const
{
	return meta_.mod_ == Modtype::BMWEnergy;
}

void Coil::SetAmplitude(double const input)
{
	ampl_.Broadcast(input);
}

void Coil::SetWave(WaveformType const input)
{
	// Energy Amp is indifferent to wave type
	if( !isEnergyModulator() ) {
		if(input == WaveformType::Sine) ampl_.SetSineBounds();
		else ampl_.SetRampBounds();
		return wave_.Broadcast(input);
	}
	return wave_.Broadcast(input);
}

void Coil::SetFrequency(double const input)
{
	freq_.Broadcast(input);
}

void Coil::SetCycles(std::size_t const input)
{
	cycles_.Broadcast(input);
}

void Coil::SetTriggerState(TrigState const state)
{
	trig_state_.SetState(state);
}

void Coil::SetAmplitude(Message& msg)
{
	switch(msg.type) {
		case MessageType::Double:
			SetAmplitude(msg.payload.dbl_msg);
			break;
		default:
 			sender_.send(CreateBMWMessage(this, BMWMsgtype::Error, Ampl, CreateMessage("Invalid Data Type")));
	}
}
void Coil::SetWave(Message& msg)
{
	switch(msg.type) {
		case MessageType::Int:
			SetWave(WaveformType(msg.payload.int_msg));
			break;
		default:
 			sender_.send(CreateBMWMessage(this, BMWMsgtype::Error, Wave, CreateMessage("Invalid Data Type")));
	}
}
void Coil::SetFrequency(Message& msg)
{
	switch(msg.type) {
		case MessageType::Int:
			SetFrequency(msg.payload.int_msg);
			break;
		default:
 			sender_.send(CreateBMWMessage(this, BMWMsgtype::Error, Freq, CreateMessage("Invalid Data Type")));
	}
}
void Coil::SetCycles(Message& msg)
{
	switch(msg.type) {
		case MessageType::Int:
			SetCycles(msg.payload.int_msg);
			break;
		default:
 			sender_.send(CreateBMWMessage(this, BMWMsgtype::Error, Cycl, CreateMessage("Invalid Data Type")));
	}
}

void Coil::SetTriggerState(Message& msg)
{
	switch(msg.type) {
		case MessageType::Int:
			SetTriggerState(TrigState(msg.payload.int_msg));
			break;
		default:
 			sender_.send(CreateBMWMessage(this, BMWMsgtype::Error, Trig, CreateMessage("Invalid Data Type")));

	}
}

void Coil::RequestAmplitude()
{
	ampl_.GetRemote();	
}

void Coil::RequestWave()
{
	wave_.GetRemote();	
}
void Coil::RequestFrequency()
{
	freq_.GetRemote();	
}
void Coil::RequestCycles()
{
	cycles_.GetRemote();
}
void Coil::RequestTriggerState()
{
	// trig_.GetRemote();	
}

void Coil::RequestStatus()
{
	// state_.GetRemote();	
}


const char* Coil::GetName() const { return meta_.name_.Get(); }
int Coil::GetID()           const { return meta_.id_.Get();   }
Modtype Coil::GetModType()  const { return meta_.mod_;  }
