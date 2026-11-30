#pragma once
#include "QwEpicChannel.h"
#include <string_view>
#include <optional>

#include "Sender.h"
#include "BMWMessages.h"
#include "BMWEpics.h"

namespace BMW
{
	class Coil;
	class Cycles : public BMWEpics<int>
	{
	public:
		// Finite: [1,510]
		// Infinite: 511
		using dataType = int;
		static constexpr dataType lower_bound_{1};
		static constexpr dataType upper_bound_{511};
		static constexpr std::string_view EPIC_PV_SUFFIX{":RCRINPUT"};
		Cycles(Coil* coil, Sender<BMWMsg>);
		Cycles(Cycles const& other);

		void Attach(std::string_view pv);
		void Update(int const& data) override;
	private:
		void WriteAcknowledgement(int status, dataType data) override;
		void ReadAcknowledgement(int status, dataType data) override;
		dataType Validate(dataType const& data) override;

		Coil* parent_;
		Sender<BMWMsg> sender_;
	};
};

