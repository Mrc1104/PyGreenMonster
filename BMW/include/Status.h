#pragma once
#include "QwEpicChannel.h"
#include "QwAtomicEpicTypes.h"
#include "QwObserver.h"
#include "Sender.h"
#include "BMWMessages.h"
#include <string_view>
#include <string>
enum Status
{
	Off = 0,
	Config,
	Trigger,
	Test,
	Unknown
};

namespace BMW
{
	class Coil;

	Status convertToStatus(int input);
	std::string stringify(Status status);

	class State : public EPICSObserver<int>
	{
		Coil* parent_{nullptr};
		EpicChannel* channel_{nullptr};
		Sender<BMWMsg> sender_{};
		AtomicEpicsType<int> status_{static_cast<int>(Status::Off)};
	public:
		static constexpr std::string_view EPIC_PV_SUFFIX{":WAVESTATE"};
		State(Coil* coil);
		State(Coil* coil, std::string_view pv, Sender<BMWMsg> sender);
		~State();
		State(State const& other);
		void Attach(std::string_view pv, Sender<BMWMsg> sender);
		Status GetStatus() const;
		bool GetConnStatus() const;

		void Update(int const& data) override;
	};


};
