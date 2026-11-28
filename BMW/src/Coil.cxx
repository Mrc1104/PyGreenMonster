#include "Coil.h"

using namespace BMW;

Coil::Coil(Meta const& meta, Sender<BMWMsg> sender)
: meta_(meta)
, sender_(sender)
, state_(this , sender)
, wave_(this  , sender)
, ampl_(this  , sender)
, cycles_(this, sender)
, freq_(this  , sender)
, trig_(this  , sender)
{
	auto pv = meta_.GetPV();
	state_.Attach(pv);
	wave_.Attach(pv);
	ampl_.Attach(pv);
	cycles_.Attach(pv);
	freq_.Attach(pv);
	trig_.Attach(pv);
	if(isEnergyModulator()) {
		ampl_ = RFVernierAmplitude(this, sender_);
		wave_.Set( WaveformType::Sine );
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

bool Coil::SetAmplitude(double const input)
{
	return ampl_.SetAndBroadcast(input);
}

bool Coil::SetWave(WaveformType const input)
{
	// Energy Amp is indifferent to wave type
	if(!isEnergyModulator() && input != wave_.Get()) {
		auto amp = ampl_.Get();
		if(input == WaveformType::Sine) ampl_ = SineAmplitude(this, sender_);
		else ampl_ = RampAmplitude(this, sender_);
		return wave_.SetAndBroadcast(input) and ampl_.SetAndBroadcast(amp);
	}
	return wave_.SetAndBroadcast(input);
}

bool Coil::SetFrequency(double const input)
{
	return freq_.SetAndBroadcast(input);
}

bool Coil::SetCycles(std::size_t const input)
{
	return cycles_.SetAndBroadcast(input);
}

bool Coil::SetTriggerState(TrigState const state)
{

	return trig_.SetAndBroadcast(state);
}



bool Coil::SetAmplitude(Message& msg)
{
	bool success = true;
	switch(msg.type) {
		case MessageType::Double:
			SetAmplitude(msg.payload.dbl_msg);
			break;
		default:
			success = false;
	}
	return success;
}
bool Coil::SetWave(Message& msg)
{
	bool success = true;
	switch(msg.type) {
		case MessageType::Int:
			SetWave(WaveformType(msg.payload.int_msg));
			break;
		default:
			success = false;
	}
	return success;
}
bool Coil::SetFrequency(Message& msg)
{
	bool success = true;
	switch(msg.type) {
		case MessageType::Int:
			SetFrequency(msg.payload.int_msg);
			break;
		default:
			success = false;
	}
	return success;
}
bool Coil::SetCycles(Message& msg)
{
	bool success = true;
	switch(msg.type) {
		case MessageType::Int:
			SetCycles(msg.payload.int_msg);
			break;
		default:
			success = false;
	}
	return success;
}

bool Coil::SetTriggerState(Message& msg)
{
	bool success = true;
	switch(msg.type) {
		case MessageType::Int:
			SetTriggerState(TrigState(msg.payload.int_msg));
			break;
		default:
			success = false;
	}
	return success;
}





bool Coil::RequestAmplitude()
{
	auto opt = ampl_.GetRemote();	
	if( opt ) {
 		sender_.send(CreateBMWMessage(this, BMWMsgtype::Update, BMWMsgSubSys::Ampl, CreateMessage(*opt)));
		return true;
	}
 	sender_.send(CreateBMWMessage(this, BMWMsgtype::Update, BMWMsgSubSys::Erro, CreateMessage("Could not access Ampl remote")));
	return false;
}

bool Coil::RequestWave()
{
	auto opt = wave_.GetRemote();	
	if( opt ) {
 		sender_.send(CreateBMWMessage(this, BMWMsgtype::Update, BMWMsgSubSys::Wave, CreateMessage(*opt)));
		return true;
	}
 	sender_.send(CreateBMWMessage(this, BMWMsgtype::Update, BMWMsgSubSys::Erro, CreateMessage("Could not access Waveform remote")));
	return false;
}
bool Coil::RequestFrequency()
{
	auto opt = freq_.GetRemote();	
	if( opt ) {
 		sender_.send(CreateBMWMessage(this, BMWMsgtype::Update, BMWMsgSubSys::Freq, CreateMessage(*opt)));
		return true;
	}
 	sender_.send(CreateBMWMessage(this, BMWMsgtype::Update, BMWMsgSubSys::Erro, CreateMessage("Could not access Frequency remote")));
	return false;
}
bool Coil::RequestCycles()
{
	auto opt = cycles_.GetRemote();	
	if( opt ) {
 		sender_.send(CreateBMWMessage(this, BMWMsgtype::Update, BMWMsgSubSys::Cycl, CreateMessage(*opt)));
		return true;
	}
 	sender_.send(CreateBMWMessage(this, BMWMsgtype::Update, BMWMsgSubSys::Erro, CreateMessage("Could not access Cycle remote")));
	return false;
}
bool Coil::RequestTriggerState()
{
	auto opt = cycles_.GetRemote();	
	if( opt ) {
 		sender_.send(CreateBMWMessage(this, BMWMsgtype::Update, BMWMsgSubSys::Trig, CreateMessage(*opt)));
		return true;
	}
 	sender_.send(CreateBMWMessage(this, BMWMsgtype::Update, BMWMsgSubSys::Erro, CreateMessage("Could not access Trigger remote")));
	return false;
}

bool Coil::RequestStatus()
{
	auto opt = state_.GetRemote();	
	if( opt ) {
 		sender_.send(CreateBMWMessage(this, BMWMsgtype::Update, BMWMsgSubSys::Stat, CreateMessage(*opt)));
		return true;
	}
 	sender_.send(CreateBMWMessage(this, BMWMsgtype::Update, BMWMsgSubSys::Erro, CreateMessage("Could not access Trigger remote")));
	return false;
}


const char* Coil::GetName() const { return meta_.name_.Get(); }
int Coil::GetID()           const { return meta_.id_.Get();   }
Modtype Coil::GetModType()  const { return meta_.mod_;  }
Status Coil::GetStatus()    const { return state_.GetStatus();}
