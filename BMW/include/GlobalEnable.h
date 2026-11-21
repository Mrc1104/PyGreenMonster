#pragma once
#include "QwEpicChannel.h"
#include "QwAtomicEpicTypes.h"
#include "QwObserver.h"

namespace BMW
{
	class MasterSwitch : public EPICSObserver<int>
	{
		static char const* EPIC_PV;
		static constexpr int ENABLE  = 1;
		static constexpr int DISABLE = 0;

		EpicChannel* channel_{nullptr};
		AtomicEpicsType<int> status_{static_cast<int>(DISABLE)};

	public:
		MasterSwitch();
		~MasterSwitch();
		MasterSwitch(MasterSwitch const& other) = delete;
		MasterSwitch& operator=(MasterSwitch const& other) = delete;

		bool Enable();
		bool Disable();
		bool isEnabled() const;


		// No-op
		void Update(int const& data) override;
	};
};
