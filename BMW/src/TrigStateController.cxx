#include "TrigStateController.h"
#include "QwEpicHandler.h"

using namespace BMW;
TrigStateController::TrigStateController(Coil* coil, Sender<BMWMsg> sender)
: parent_(coil)
, sender_(sender)
{}


TrigStateController::~TrigStateController()
{
	if(status_) status_->StopMonitoring(this);
}


TrigStateController::TrigStateController(TrigStateController const& other)
: enable_btn_(other.enable_btn_)
, disable_btn_(other.disable_btn_)
, status_(other.status_)
{
	if(status_) status_->StartMonitoring(this);	
}

TrigStateController& TrigStateController::operator=(TrigStateController const& other)
{
	if( this == &other ) return *this;
	if(status_) status_->StopMonitoring(this);	
	enable_btn_ = other.enable_btn_;
	disable_btn_= other.disable_btn_;
	status_     = other.status_;
	if(status_) status_->StartMonitoring(this);	
	return *this;
}

void TrigStateController::Attach(std::string_view pv)
{
	auto& epic   = EpicHandler::Instance();
	enable_btn_  = epic.ConnectChannel( AppendPVSuffix(pv, ENABLE_EPIC_PV_SUFFIX).c_str() );
	disable_btn_ = epic.ConnectChannel( AppendPVSuffix(pv, DISABLE_EPIC_PV_SUFFIX).c_str());
	status_      = epic.ConnectChannel( AppendPVSuffix(pv, STATUS_EPIC_PV_SUFFIX).c_str() );

	status_->StartMonitoring(this);
}


void TrigStateController::SetState(TrigState desired)
{

	auto* target = (desired == TrigState::BMWEnable)
					? enable_btn_
					: disable_btn_;
	if(!target) return;
	target->PutAsync(1,
			[this, desired](int status){
						AsyncCallbackHandler(parent_, sender_, Trig, status, static_cast<int>(desired));
			});
}


void TrigStateController::Update(int const& current_state)
{
	sender_.send(
		CreateBMWMessage( parent_, BMWMsgtype::Update, Stat, CreateMessage(current_state) )
	);
}
