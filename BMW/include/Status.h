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
		using dataType = int;
		Coil* parent_;
		Sender<BMWMsg> sender_;

		void WriteAcknowledgement(int status, dataType data) override;
		void ReadAcknowledgement(int status, dataType data) override;
		dataType Validate(dataType const& data) override;
	public:
		static constexpr std::string_view EPIC_PV_SUFFIX{":WAVESTATE"};
		State(Coil* coil, Sender<BMWMsg> sender);
		~State();
		State(State const& other);
		void Attach(std::string_view pv);

		void Update(int const& data) override;
	};


};
