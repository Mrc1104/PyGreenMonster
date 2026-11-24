#pragma once

#include "QwEpicChannel.h"
#include <string_view>
#include <optional>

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
		void Set(dataType input);
		bool SetAndBroadcast(dataType input);
		bool Broadcast();
		dataType Get() const;
		std::optional<int> GetRemote() const;

		void Update(int const& data) override;
	private:
		Coil* parent_;
		Sender<BMWMsg> sender_;
		AtomicEpicsType<dataType> value_; // Units: [Hz]
	};
};
