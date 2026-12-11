#include "Manager.h"
#include <cstdlib>
#include <iostream>
#include <new>
#include "Coil.h"

using namespace BMW;

Manager::Manager()
: outgoing_{}
, sender_(outgoing_)
, incoming_{}
, incoming_sender_(incoming_)
, enable_switch_{}
, mem_coils_(sender_)
{
	worker_  = InterruptThread([this]{
		int i = 0;
		while(true) {
			i++;
			auto msg = this->incoming_.wait_and_pop();
			HandleMsg(msg);
			DeleteBMWMessage(&msg);
		}
	});
}

// How to prevent leaking memory from the queues...?
Manager::~Manager() {
	CleanUp();
}

Manager::CoilMemManager::CoilMemManager(Sender<BMWMsg> sender)
: items_{0}
, coils_{nullptr}
{
	auto view = MetaData::Instance().GetHallA();
	items_ = static_cast<std::size_t>( std::ranges::distance(view) );
	if( items_ == 0) return;
	// DEBUG: TODO DELTE ME
	items_ = 1;
	coils_ = static_cast<Coil*>( std::malloc(items_ * sizeof(Coil)) );
	if(!coils_) {
		items_ = 0;
		return;
	}
	std::size_t idx = 0;
	for(auto& data : view) {
		new (coils_ + idx++) Coil(data, sender);
		// DEBUG: TODO DELETE ME
		break;
	}
}

Manager::CoilMemManager::~CoilMemManager()
{
	for( std::size_t i = 0; i < items_; i++) {
		coils_[i].~Coil();
	}
	std::free( coils_ );
}
Coil* Manager::CoilMemManager::GetListofCoils(std::size_t& size)
{
	size = items_;
	return coils_;
}


Manager& Manager::Instance()
{
	static Manager instance;
	return instance;
}

Receiver<BMWMsg>* Manager::GetOutgoing() { return &outgoing_; }
Sender<BMWMsg>*   Manager::GetIncoming() { return &incoming_sender_; }

void Manager::CleanUp()
{
	worker_.interrupt();
	if(worker_.joinable()) worker_.join();
}


Coil* Manager::GetListofCoils(std::size_t& size)
{
	return mem_coils_.GetListofCoils(size);
}

void Manager::HandleMsg(BMWMsg& msg)
{
	// PrintBMWMsg(&msg);
	switch(msg.msg_type) {
		case BMWMsgtype::Request:
			HandleRequestMsg(msg);
			break;
		case BMWMsgtype::Command:
			break;
		case BMWMsgtype::Update:
			HandleUpdateMsg(msg);
			break;
	}
}

bool Manager::CheckMsgHealth(BMWMsg& msg)
{
	bool healthy = true;
	if( !msg.coil ) {
 		sender_.send(CreateBMWMessage(msg.coil, Request, Erro, CreateMessage("No valid coil was given!")));
		healthy = false;
	}
	return healthy;
}
void Manager::HandleRequestMsg(BMWMsg& msg)
{
	if( !CheckMsgHealth(msg) ) {
		return;
	}
	auto* coil = static_cast<Coil*>( msg.coil );
	switch(msg.msg_sys) {
		case BMWMsgSubSys::Freq:
			coil->RequestFrequency();
			break;
		case BMWMsgSubSys::Ampl:
			coil->RequestAmplitude();
			break;
		case BMWMsgSubSys::Cycl:
			coil->RequestCycles();
			break;
		case BMWMsgSubSys::Wave:
			coil->RequestWave();
			break;
		case BMWMsgSubSys::Trig:
			coil->RequestTriggerState();
			break;
		case BMWMsgSubSys::Stat:
			coil->RequestStatus();
			break;
		default:
 			sender_.send(CreateBMWMessage(coil, Request, Erro, CreateMessage("Unknown Request")));
	}
}

void Manager::HandleUpdateMsg(BMWMsg& msg)
{
	if( !CheckMsgHealth(msg) ) {
		return;
	}
	auto* coil = static_cast<Coil*>( msg.coil );
	switch(msg.msg_sys) {
		case BMWMsgSubSys::Freq:
			coil->SetFrequency(msg.msg);
			break;
		case BMWMsgSubSys::Ampl:
			coil->SetAmplitude(msg.msg);
			break;
		case BMWMsgSubSys::Cycl:
			coil->SetCycles(msg.msg);
			break;
		case BMWMsgSubSys::Wave:
			coil->SetWave(msg.msg);
			break;
		case BMWMsgSubSys::Trig:
			coil->SetTriggerState(msg.msg);
			break;
		case BMWMsgSubSys::Stat:
			// We don't have write permission
			break;
		default:
 			sender_.send(CreateBMWMessage(coil, Request, Erro, CreateMessage("Unknown Request")));
	}
}


//////////////////////////////////////
//// C API
//////////////////////////////////////
void BMWShutdown() { Manager::Instance().CleanUp(); }
BMWReceiver GetBMWReceiver() { return Manager::Instance().GetOutgoing(); }
BMWSender GetBMWSender()     { return Manager::Instance().GetIncoming(); }

bool CheckForMsg(BMWReceiver receiver, BMWMsg* msg)
{
	auto* receiv = static_cast<Receiver<BMWMsg>*>( receiver );
	return receiv->try_and_pop(*msg);
}

void SendMsg(BMWSender sender, BMWMsg* msg)
{
	auto* send = static_cast<Sender<BMWMsg>*>( sender );
	send->send(*msg);
}
