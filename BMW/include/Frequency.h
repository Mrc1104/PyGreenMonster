#pragma once

#include "QwEpicChannel.h"
#include <string_view>

#include "Sender.h"
#include "BMWMessages.h"
#include "BMWEpics.h"

namespace BMW {
	class Coil;
	class Frequency : public BMWEpics<int>
	{
	public:
		// Can the frequency be floating-point?
		// Or do they have to be integral values?
		using dataType = int;
		static constexpr dataType lower_bound_{10};
		static constexpr dataType upper_bound_{250};
		static constexpr std::string_view EPIC_PV_SUFFIX{":FREQUENCY"};

		Frequency(Coil* coil, Sender<BMWMsg>);
		Frequency(Frequency const& other);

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
