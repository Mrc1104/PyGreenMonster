#include "Status.h"
#include <string_view>
#include <string>
#include "Coil.h"
#include "QwEpicHandler.h"

using namespace BMW;
Status BMW::convertToStatus(int input)
{
	Status state = Status::Unknown;
	switch(static_cast<Status>( input )) {
		case Status::Off:     state = Status::Off;    break;
		case Status::Config:  state = Status::Config; break;
		case Status::Trigger: state = Status::Trigger;break;
		case Status::Test:    state = Status::Test;   break;
		case Status::Unknown: state = Status::Unknown;break;
	}
	return state;
}

std::string BMW::stringify(Status status)
{
	std::string str;
	switch(status) {
		case Status::Off:     str = "Off";    break;
		case Status::Config:  str = "Config"; break;
		case Status::Trigger: str = "Trigger";break;
		case Status::Test:    str = "Test";   break;
		case Status::Unknown: str = "Unknown";break;
	}
	return str;
}

State::State(Coil* coil)
: BMWEpics()
, parent_{coil}
, sender_{nullptr}
, status_{static_cast<int>(Status::Off)} {}


State::State(Coil* coil, std::string_view pv, Sender<BMWMsg> sender) : State(coil)
{
	Attach(pv, sender);
}

State::~State()
{
	parent_  = nullptr;
}

State::State(State const& other)
: BMWEpics(other)
, parent_(other.parent_)
, sender_(other.sender_)
{
	status_.Store(other.status_.Load());
}

void State::Attach(std::string_view pv, Sender<BMWMsg> sender)
{
	AttachChannel(AppendPVSuffix(pv, EPIC_PV_SUFFIX).c_str());
	sender_ = sender;
}


Status State::GetStatus() const { return convertToStatus(status_.Load()); }
bool State::GetConnStatus() const { return GetChannel()->isConnected(); }
void State::Update(int const& data)
{
	status_.Store(data);
 	sender_.send(CreateBMWMessage(nullptr, Request, Freq, CreateMessage(5)));
	
}

