#pragma once
#include <string_view>
#include <string>
#include "QwAtomicEpicTypes.h"
#include "Sender.h"
#include "BMWMessages.h"
#include "BMWEpics.h"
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

	class State : public BMWEpics<int>
	{
		Coil* parent_{nullptr};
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
