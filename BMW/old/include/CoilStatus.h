#pragma once
#include "QwEpicChannel.h"
#include "QwObserver.h"
#include "QwAtomicEpicTypes.h"
#include <string_view>
#include <string>
namespace BMW
{
	enum class CoilStatus
	{
		Off,
		Config,
		Trigger,
		Test,
		Unknown
	};
	CoilStatus convertToCoilState(int input);

	class CoilState // : public EPICSObserver<int>
	{
		EpicChannel* channel;
		AtomicEpicsType<int> status_;
		std::string name_;	
	public:
		CoilState(std::string_view name);
		CoilStatus GetState() const;
		// void Update(double const& data) override;
	};
}; // namespace BMW
