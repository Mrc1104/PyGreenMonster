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
: parent_{coil}
, channel_{nullptr}
, sender_{nullptr}
, status_{static_cast<int>(Status::Off)} {}


State::State(Coil* coil, std::string_view pv, Sender<BMWMsg> sender) : State(coil)
{
	Attach(pv, sender);
}

State::~State()
{
	if(channel_) channel_->StopMonitoring(this);
	parent_  = nullptr;
	channel_ = nullptr;
}

State::State(State const& other)
: parent_(other.parent_)
, channel_(other.channel_)
, sender_(other.sender_)
{
	if(channel_) channel_->StartMonitoring(this);
	status_.Store(other.status_.Load());
}

void State::Attach(std::string_view pv, Sender<BMWMsg> sender)
{
	if(channel_) channel_->StopMonitoring(this);
	std::string suffix{};
	if(pv.find(EPIC_PV_SUFFIX) == std::string_view::npos) {
		suffix = std::string(EPIC_PV_SUFFIX);
	}
	std::string null_term_string = std::string(pv) + suffix;
	channel_ = EpicHandler::Instance().ConnectChannel(null_term_string.c_str());
	channel_->StartMonitoring(this);
	sender_ = sender;
}


Status State::GetStatus() const { return convertToStatus(status_.Load()); }
bool State::GetConnStatus() const { return channel_->isConnected(); }
void State::Update(int const& data)
{
	status_.Store(data);
 	sender_.send(CreateBMWMessage(nullptr, Request, Freq, CreateMessage(5)));
	
}

