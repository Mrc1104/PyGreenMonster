#pragma once
#include <string_view>
#include <string>
#include <optional>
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
		Coil* parent_;
		Sender<BMWMsg> sender_;
		AtomicEpicsType<int> status_;
	public:
		static constexpr std::string_view EPIC_PV_SUFFIX{":WAVESTATE"};
		State(Coil* coil, Sender<BMWMsg> sender);
		~State();
		State(State const& other);
		void Attach(std::string_view pv);
		Status GetStatus() const;
		bool GetConnStatus() const;

		std::optional<int> GetRemote() const;

		void Update(int const& data) override;
	};


};
