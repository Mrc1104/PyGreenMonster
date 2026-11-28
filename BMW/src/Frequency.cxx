#include "Frequency.h"
#include "QwEpicHandler.h"
#include <algorithm>
using namespace BMW;

Frequency::Frequency(Coil* coil, Sender<BMWMsg> sender)
: BMWEpics()
, parent_{coil}
, sender_{sender}
, value_{lower_bound_}
{ }

Frequency::Frequency(Frequency const& other)
: BMWEpics(other)
, parent_(other.parent_)
, sender_(other.sender_)
{
	value_.Store( other.value_.Load() );
}
void Frequency::Set(dataType input) {

	value_.Store( std::clamp(input, lower_bound_, upper_bound_) );
}

bool Frequency::SetAndBroadcast(dataType input)
{
	Set(input);
	return Broadcast();
}
bool Frequency::Broadcast()
{
	if(!GetChannel()) {
		return false;
	}
	auto fut = GetChannel()->PutAsync(Get());
	try {
		fut.get();
	} catch(std::runtime_error const& e) {
		std::string err_msg = "Error Setting Frequency: "  + std::string( e.what() );
 		sender_.send(CreateBMWMessage(parent_, Error, Freq, CreateMessage(err_msg.c_str())));
		return false;
	}
	// TODO: Send to Remex
	return true;
}

Frequency::dataType BMW::Frequency::Get() const { return value_.Load(); }

void Frequency::Attach(std::string_view pv)
{
	AttachChannel(AppendPVSuffix(pv, EPIC_PV_SUFFIX).c_str());
}

std::optional<int> Frequency::GetRemote()
{
	if(!GetChannel()) return std::nullopt;
	try {
		auto fut = GetChannel()->GetAsync<int>();
		return std::optional<int>{fut.get()};
	} catch(std::runtime_error const& e) {
		std::string err_msg = "Error Reading Remote Frequency: "  + std::string( e.what() );
 		sender_.send(CreateBMWMessage(parent_, Error, Freq, CreateMessage(err_msg.c_str())));
		return std::nullopt;
	}
}

void Frequency::Update(int const& data)
{
	value_.Store(data);
 	sender_.send(CreateBMWMessage(parent_, BMWMsgtype::Update, Freq, CreateMessage(data)));
}
