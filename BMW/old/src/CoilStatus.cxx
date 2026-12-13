#include "CoilStatus.h"
#include "QwEpicHandler.h"
using namespace BMW;
CoilStatus BMW::convertToCoilState(int input)
{
	CoilStatus state = CoilStatus::Unknown;
	switch(static_cast<CoilStatus>( input )) {
		case CoilStatus::Off:     state = CoilStatus::Off;    break;
		case CoilStatus::Config:  state = CoilStatus::Config; break;
		case CoilStatus::Trigger: state = CoilStatus::Trigger;break;
		case CoilStatus::Test:    state = CoilStatus::Test;   break;
		case CoilStatus::Unknown: state = CoilStatus::Unknown;break;
	}
	return state;
}


CoilState::CoilState(std::string_view name)
: status_{static_cast<int>(CoilStatus::Unknown)}
{
	std::string name_ = std::string(name) + ":WAVESTATE";
	channel = EpicHandler::Instance().ConnectChannel(name_.c_str());

}

CoilStatus CoilState::GetState() const { return  convertToCoilState(status_.Load()); }

/*
void CoilState::Update(double const& data) 
{
	status_.Store(data);
}
*/
