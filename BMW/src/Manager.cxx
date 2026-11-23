#include "Manager.h"
#include <iostream>

using namespace BMW;

Manager::Manager()
: outgoing_{}
, sender_(outgoing_)
, incoming_{}
, incoming_sender_(incoming_)
, enable_switch_{}
{
	for([[maybe_unused]] auto& data : meta_.GetHallA()) {
		coils_.emplace_back( data , sender_);
	}

	worker_  = InterruptThread([this]{
		int i = 0;
		while(true) {
			i++;
			auto msg = this->incoming_.wait_and_pop();
			PrintBMWMsg(&msg);
			DeleteBMWMessage(&msg);
 			sender_.send(CreateBMWMessage(nullptr, Request, Freq, CreateMessage(5)));
		}
	});
}

// How to prevent leaking memory from the queues...?
Manager::~Manager() {
	CleanUp();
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
	size = coils_.size();
	return coils_.data();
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
