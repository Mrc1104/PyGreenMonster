#include "Frequency.h"
#include "QwEpicHandler.h"
#include <algorithm>
#include "ErrorHandling.h"
using namespace BMW;

Frequency::Frequency(Coil* coil, Sender<BMWMsg> sender)
: BMWEpics()
, parent_{coil}
, sender_{sender}
{ }

Frequency::Frequency(Frequency const& other)
: BMWEpics(other)
, parent_(other.parent_)
, sender_(other.sender_) { }

void Frequency::WriteAcknowledgement(int status, dataType data)
{
	AsyncCallbackHandler(parent_, sender_, Freq, status, data, "Write Ack: ");
}

void Frequency::ReadAcknowledgement(int status, dataType data)
{
	AsyncCallbackHandler(parent_, sender_, Freq, status, data, "Read Ack: ");
}
Frequency::dataType Frequency::Validate(dataType const& data)
{
	return std::clamp(data, lower_bound_, upper_bound_);
}

void Frequency::Attach(std::string_view pv)
{
	AttachChannel(AppendPVSuffix(pv, EPIC_PV_SUFFIX).c_str());
}

void Frequency::Update(int const& data)
{
 	sender_.send(CreateBMWMessage(parent_, BMWMsgtype::Update, Freq, CreateMessage(data)));
}
