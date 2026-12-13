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
, mem_coils_()
{
}

// How to prevent leaking memory from the queues...?
Manager::~Manager() {
	CleanUp();
}

Manager::CoilMemManager::CoilMemManager()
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
	for(auto& meta : view) {
		new (coils_ + idx++) Coil(meta);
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
std::span<Coil> Manager::CoilMemManager::GetSpanofCoils()
{
	return std::span(coils_, items_);
}

std::span<Coil> Manager::GetSpanofCoils()
{
	return mem_coils_.GetSpanofCoils();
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
