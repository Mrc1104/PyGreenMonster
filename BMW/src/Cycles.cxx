#include "Cycles.h"
#include "QwEpicHandler.h"
#include <algorithm>
#include "ErrorHandling.h"
using namespace BMW;


Cycles::Cycles(Coil* coil, Sender<BMWMsg> sender)
: BMWEpics()
, parent_{coil}
, sender_{sender} {}


Cycles::Cycles(Cycles const& other)
: BMWEpics(other)
, parent_(other.parent_)
, sender_(other.sender_)
{ }

void Cycles::Attach(std::string_view pv)
{
	AttachChannel(AppendPVSuffix(pv, EPIC_PV_SUFFIX).c_str());
}

void Cycles::Update(int const& data)
{
 	sender_.send(CreateBMWMessage(parent_, BMWMsgtype::Update, Cycl, CreateMessage(data)));
}

void Cycles::WriteAcknowledgement(int status, dataType data)
{
	AsyncCallbackHandler(parent_, sender_, Cycl, status, data, "Write Ack: ");
}
void Cycles::ReadAcknowledgement(int status, dataType data)
{
	AsyncCallbackHandler(parent_, sender_, Cycl, status, data, "Read Ack: ");
}
Cycles::dataType Cycles::Validate(dataType const& data)
{
	return std::clamp(data, lower_bound_, upper_bound_);
}
