#pragma once
#include <type_traits>
#include <string_view>
#include <utility>
#include <limits>
#include <functional>
#include "QwEpicChannel.h"
#include "QwEpicHandler.h"

enum class BMWParams
{
	Amplitude,
	SineAmplitude,
	RampAmplitude,
	EnergyAmplitude,
	Frequency,
	Waveform,
	Cycles,
	State,
};

enum class WaveType : int
{
	Sine = 0,
	Ramp = 1,
	Unknown
};

enum class TriggerStat : int
{
	Enable  = 0,
	Disable = 1
};

enum class CoilState : int
{
	Off = 0,
	Config,
	Trigger,
	Test,
	Unknown
};

template<BMWParams P>
struct BMWParamTraits;

template<>
struct BMWParamTraits<BMWParams::Amplitude>
{
	using valueType = double;
	static constexpr std::string_view EPIC_PV_SUFFIX{":AMPLITUDE"};
    static constexpr valueType lower_bound = std::numeric_limits<valueType>::lowest();
    static constexpr valueType upper_bound = std::numeric_limits<valueType>::max();
	static valueType Clamp(valueType const input) {
		return std::clamp(input, lower_bound, upper_bound);
	}
};
template<>
struct BMWParamTraits<BMWParams::SineAmplitude> : BMWParamTraits<BMWParams::Amplitude>
{
	// Units V
	static constexpr valueType lower_bound{0.0};
	static constexpr valueType upper_bound{1.0};
	static valueType Clamp(valueType const input) {
		return std::clamp(input, lower_bound, upper_bound);
	}
};
template<>
struct BMWParamTraits<BMWParams::RampAmplitude> : BMWParamTraits<BMWParams::Amplitude>
{
	// Units A
	static constexpr valueType lower_bound{-0.5};
	static constexpr valueType upper_bound{+0.5};
	static valueType Clamp(valueType const input) {
		return std::clamp(input, lower_bound, upper_bound);
	}
};
template<>
struct BMWParamTraits<BMWParams::EnergyAmplitude> : BMWParamTraits<BMWParams::Amplitude>
{
	// Units MeV
	static constexpr valueType lower_bound{-1.178};
	static constexpr valueType upper_bound{+1.178};
	static valueType Clamp(valueType const input) {
		return std::clamp(input, lower_bound, upper_bound);
	}
};

template<>
struct BMWParamTraits<BMWParams::Frequency>
{
	using valueType = double;
	static constexpr std::string_view EPIC_PV_SUFFIX{":FREQUENCY"};
	static constexpr valueType lower_bound{10};
	static constexpr valueType upper_bound{250};
	static valueType Clamp(valueType const input) {
		return std::clamp(input, lower_bound, upper_bound);
	}
};
template<>
struct BMWParamTraits<BMWParams::Cycles>
{
	using valueType = double;
	static constexpr std::string_view EPIC_PV_SUFFIX{":RCRINPUT"};
	static constexpr valueType lower_bound{1};
	static constexpr valueType upper_bound{511}; // 511     is infinite
	                                              // [1-510] is finite
	static valueType Clamp(valueType const input) {
		return std::clamp(input, lower_bound, upper_bound);
	}
};

template<>
struct BMWParamTraits<BMWParams::Waveform>
{
	using valueType = WaveType;
	static constexpr std::string_view EPIC_SINE_SUFFIX{":SINEWAVE"};
	static constexpr std::string_view EPIC_RAMP_SUFFIX{":RAMPWAVE"};
	static constexpr valueType lower_bound{0};
	static constexpr valueType upper_bound{1};
	static valueType Clamp(valueType const input) {
		return std::clamp(input, lower_bound, upper_bound);
	}
};
template<>
struct BMWParamTraits<BMWParams::State>
{
	using valueType = TriggerStat;
	static constexpr std::string_view STATUS_EPIC_PV_SUFFIX{":WAVESTATE"};
	static constexpr std::string_view ENABLE_EPIC_PV_SUFFIX{":TRIGSTATEBTN"};
	static constexpr std::string_view DISABLE_EPIC_PV_SUFFIX{":STOPBTN"};
	static constexpr valueType lower_bound{0};
	static constexpr valueType upper_bound{1};
	static valueType Clamp(valueType const input) {
		return std::clamp(input, lower_bound, upper_bound);
	}

};

namespace detail
{
	inline EpicChannel* connect(std::string_view pv, std::string_view suffix) {
		std::string full_name;
		full_name.reserve( pv.size() + suffix.size() );
		full_name.append(pv);
		full_name.append(suffix);
		return EpicHandler::Instance().ConnectChannel(full_name.c_str());

	}
};

template<BMWParams P, typename Traits = BMWParamTraits<P>>
class CoilParameter
{
public:
	using valueType = typename Traits::valueType;
    using PutCallback = std::function<void(int status)>;
    using GetCallback = std::function<void(int status, valueType value)>;
	static constexpr std::string_view EPIC_PV_SUFFIX = Traits::EPIC_PV_SUFFIX;
	
	CoilParameter(std::string_view pv)
	: channel_(detail::connect(pv, EPIC_PV_SUFFIX)) {}

	void PutAsync(valueType const input, PutCallback cb)
	{
		auto clamped = Traits::Clamp(input);
		channel_->PutAsync(clamped, std::move(cb));
	}

	void GetAsync(GetCallback cb)
	{
		channel_->GetAsync<valueType>(std::move(cb));
	}
private:
	EpicChannel* channel_;
};


template<>
class CoilParameter<BMWParams::Waveform>
{
public:
	using Traits    = BMWParamTraits<BMWParams::Waveform>;
	using valueType = typename Traits::valueType;
	using underLyingType = std::underlying_type_t<valueType>;
    using PutCallback = std::function<void(int status)>;
    using GetCallback = std::function<void(int status,  valueType value)>;
	CoilParameter(std::string_view pv)
	: sine_(detail::connect(pv, Traits::EPIC_SINE_SUFFIX))
	, ramp_(detail::connect(pv, Traits::EPIC_RAMP_SUFFIX)) {}
		
	void PutAsync(valueType const input, PutCallback cb)
	{
		if( input == WaveType::Sine) {
			sine_->PutAsync(1, std::move(cb));
		} else {
			ramp_->PutAsync(1, std::move(cb));
		}
	}

	void GetAsync(GetCallback cb)
	{
			sine_->GetAsync<underLyingType>(
				[ramp = ramp_, cb = std::move(cb)](int sine_status, underLyingType sine_val) mutable {
					if (sine_status != ECA_NORMAL) {
						cb(sine_status, WaveType::Unknown); // or default enum value
						return;
					}
					if (sine_val != 0) {
						cb(0, WaveType::Sine);
						return;
					}
					ramp->GetAsync<underLyingType>([cb = std::move(cb)](int ramp_status, underLyingType ramp_val) {
						if (ramp_status != ECA_NORMAL) {
							cb(ramp_status, WaveType::Unknown);
							return;
						}
						cb(0, (ramp_val != 0) ? WaveType::Ramp : WaveType::Unknown);
					});
			});
	}
	
private:
	EpicChannel* sine_;
	EpicChannel* ramp_;
};


template<>
class CoilParameter<BMWParams::State>
{
public:
	using Traits    = BMWParamTraits<BMWParams::State>;
	using valueType = typename Traits::valueType;
	using triggerType = std::underlying_type_t<valueType>;
	using stateType = std::underlying_type_t<CoilState>;
    using PutCallback = std::function<void(int status)>;
    using GetCallback = std::function<void(int status, CoilState value)>;
	CoilParameter(std::string_view pv)
	: status_(detail::connect(pv, Traits::STATUS_EPIC_PV_SUFFIX))
	, enable_btn_(detail::connect(pv, Traits::ENABLE_EPIC_PV_SUFFIX))
	, disable_btn_(detail::connect(pv, Traits::DISABLE_EPIC_PV_SUFFIX)) {}
	
	void PutAsync(valueType const input, PutCallback cb)
	{
		auto* target = (input == TriggerStat::Enable)
						? enable_btn_
						: disable_btn_;
		target->PutAsync(1, std::move(cb));
	}

	void GetAsync(GetCallback cb)
	{
		auto adapter = [cb = std::move(cb)](int status, stateType rawValue) {
			cb(status, static_cast<CoilState>(rawValue));
		};
		status_->GetAsync<stateType>(std::move(adapter));
	}

private:
    EpicChannel* status_;
    EpicChannel* enable_btn_;
    EpicChannel* disable_btn_;	

};
