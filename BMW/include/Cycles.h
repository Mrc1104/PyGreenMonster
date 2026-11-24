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
		static constexpr int lower_bound_{1};
		static constexpr int upper_bound_{511};
		static constexpr std::string_view EPIC_PV_SUFFIX{":RCRINPUT"};
		Cycles(Coil* coil, Sender<BMWMsg>);
		Cycles(Cycles const& other);

		void Attach(std::string_view pv);
		void Set(int input);
		bool Broadcast();
		bool SetAndBroadcast(int input);
		int  Get() const;
		std::optional<int> GetRemote() const;

		void Update(int const& data) override;
	private:
		Coil* parent_;
		Sender<BMWMsg> sender_;
		AtomicEpicsType<int> cycles_;
	};
};

