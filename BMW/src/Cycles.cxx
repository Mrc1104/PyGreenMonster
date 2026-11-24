#include "Cycles.h"
#include "QwEpicHandler.h"
#include <algorithm>
using namespace BMW;


Cycles::Cycles(Coil* coil, Sender<BMWMsg> sender)
: BMWEpics()
, parent_{coil}
, sender_{sender}
, cycles_{lower_bound_} {}


Cycles::Cycles(Cycles const& other)
: BMWEpics(other)
, parent_(other.parent_)
, sender_(other.sender_)
{
	cycles_.Store(other.cycles_.Load());
}

void Cycles::Attach(std::string_view pv)
{
	AttachChannel(AppendPVSuffix(pv, EPIC_PV_SUFFIX).c_str());
}

void Cycles::Set(int input)
{
	cycles_.Store( std::clamp(input, lower_bound_, upper_bound_) );
}

bool Cycles::Broadcast()
{
	if(!GetChannel()) {
		return false;
	}
	auto fut = GetChannel()->PutAsync(Get());
	try {
		fut.get();
	} catch(std::runtime_error const& e) {
		std::cerr << "Error Setting Cycles: " << e.what() << '\n';
		return false;
	}
	// TODO: Send to Remex
	return true;
}

bool Cycles::SetAndBroadcast(int input)
{
	Set(input);
	return Broadcast();
}

int Cycles::Get() const { return cycles_.Load(); }

std::optional<int> Cycles::GetRemote() const
{
	if(!GetChannel()) return std::nullopt;
	try {
		auto fut = GetChannel()->GetAsync<int>();
		return std::optional<int>{fut.get()};
	} catch(std::runtime_error const& e) {
		std::cerr << "Error Setting Cycles: " << e.what() << '\n';
		return std::nullopt;
	}
}

void Cycles::Update(int const& data)
{
	cycles_.Store(data);
 	sender_.send(CreateBMWMessage(parent_, BMWMsgtype::Update, Cycl, CreateMessage(data)));
}

