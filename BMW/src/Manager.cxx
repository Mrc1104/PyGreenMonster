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
			if( HandleMsg(msg) == false )
 				sender_.send(CreateBMWMessage(msg.coil, Error, Erro, CreateMessage("Failed to Handle Msg")));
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
	coils_ = static_cast<Coil*>( std::malloc(items_ * sizeof(Coil)) );
	if(!coils_) {
		items_ = 0;
		return;
	}
	std::size_t idx = 0;
	for(auto& data : view) {
		new (coils_ + idx++) Coil(data, sender);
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

bool Manager::HandleMsg(BMWMsg& msg)
{
	// PrintBMWMsg(&msg);
	int status = true;
	switch(msg.msg_type) {
		case BMWMsgtype::Request:
			status = HandleRequestMsg(msg);
			break;
		case BMWMsgtype::Command:
			break;
		case BMWMsgtype::Update:
			status = HandleUpdateMsg(msg);
			break;
	}
	return status;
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
bool Manager::HandleRequestMsg(BMWMsg& msg)
{
	if( !CheckMsgHealth(msg) ) {
		return false;
	}
	auto* coil = static_cast<Coil*>( msg.coil );
	bool success = false;
	switch(msg.msg_sys) {
		case BMWMsgSubSys::Freq:
			success = coil->RequestFrequency();
			break;
		case BMWMsgSubSys::Ampl:
			success = coil->RequestAmplitude();
			break;
		case BMWMsgSubSys::Cycl:
			success = coil->RequestCycles();
			break;
		case BMWMsgSubSys::Wave:
			success = coil->RequestWave();
			break;
		case BMWMsgSubSys::Trig:
			success = coil->RequestTriggerState();
			break;
		case BMWMsgSubSys::Stat:
			success = coil->RequestStatus();
			break;
		default:
 			sender_.send(CreateBMWMessage(coil, Request, Erro, CreateMessage("Unknown Request")));
	}
	return success;
}

bool Manager::HandleUpdateMsg(BMWMsg& msg)
{
	if( !CheckMsgHealth(msg) ) {
		return false;
	}
	auto* coil = static_cast<Coil*>( msg.coil );
	bool success = false;
	switch(msg.msg_sys) {
		case BMWMsgSubSys::Freq:
			success = coil->SetFrequency(msg.msg);
			break;
		case BMWMsgSubSys::Ampl:
			success = coil->SetAmplitude(msg.msg);
			break;
		case BMWMsgSubSys::Cycl:
			success = coil->SetCycles(msg.msg);
			break;
		case BMWMsgSubSys::Wave:
			success = coil->SetWave(msg.msg);
			break;
		case BMWMsgSubSys::Trig:
			success = coil->SetTriggerState(msg.msg);
			break;
		case BMWMsgSubSys::Stat:
			// We don't have write permission
			success = true;
			break;
		default:
 			sender_.send(CreateBMWMessage(coil, Request, Erro, CreateMessage("Unknown Request")));
	}
	return success;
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
