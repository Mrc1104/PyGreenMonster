#pragma once
#include "Sender.h"
#include "BMWMessages.h"
#include "BMWEpics.h" // for AppendPVSuffix
#include "QwObserver.h"
#include "ErrorHandling.h"
#include "TriggerState.h" // TODO: Delete and move enum here
namespace BMW
{
	class TrigStateController : public EPICSObserver<int>
	{
		// Write Only Enable Contoller
		EpicChannel* enable_btn_{nullptr};
		// Write Only Disable Contoller
		EpicChannel* disable_btn_{nullptr};
		// Read Only Status Controller
		EpicChannel* status_{nullptr};


		Coil* parent_;
		Sender<BMWMsg> sender_;
	public:
		static constexpr std::string_view STATUS_EPIC_PV_SUFFIX{":WAVESTATE"};
		static constexpr std::string_view ENABLE_EPIC_PV_SUFFIX{":TRIGSTATEBTN"};
		static constexpr std::string_view DISABLE_EPIC_PV_SUFFIX{":STOPBTN"};
		
		TrigStateController(Coil* coil, Sender<BMWMsg> sender);
		~TrigStateController();
		TrigStateController(TrigStateController const& other);
		TrigStateController& operator=(TrigStateController const& other);

		void Attach(std::string_view pv);
		void SetState(TrigState desired);
	
		void Update(int const& current_state) override;

	};
}; // namespace BMW
