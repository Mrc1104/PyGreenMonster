#include "Status.h"
#include <string_view>
#include <string>
#include "Coil.h"
#include "QwEpicHandler.h"
#include "ErrorHandling.h"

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

State::State(Coil* coil, Sender<BMWMsg> sender)
: BMWEpics()
, parent_{coil}
, sender_{sender} {}

State::~State()
{
	parent_  = nullptr;
}

State::State(State const& other)
: BMWEpics(other)
, parent_(other.parent_)
, sender_(other.sender_)
{ }

void State::Attach(std::string_view pv)
{
	AttachChannel(AppendPVSuffix(pv, EPIC_PV_SUFFIX).c_str());
}


void State::Update(int const& data)
{
 	sender_.send(CreateBMWMessage(parent_, BMWMsgtype::Update, Stat, CreateMessage(data)));
}

void State::WriteAcknowledgement(int status, dataType data)
{
	AsyncCallbackHandler(parent_, sender_, Stat, status, data, "Write Ack: ");
}
void State::ReadAcknowledgement(int status, dataType data)
{
	AsyncCallbackHandler(parent_, sender_, Stat, status, data, "Read Ack: ");
}
State::dataType State::Validate(dataType const& data)
{
	Status stat = static_cast<Status>(data);
	switch( stat ) {
		case Status::Off:     break;
		case Status::Config:  break;
		case Status::Trigger: break;
		case Status::Test:    break;
		case Status::Unknown: [[fallthrough]]
		default:
 			sender_.send(
					CreateBMWMessage(parent_, Error, Stat, CreateMessage("Unknown Beam Mod State Requested. Setting to OFF"))
			);
			stat = Status::Off;
	}
	return static_cast<dataType>( stat );
}
