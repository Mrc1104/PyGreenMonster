#pragma once
#include <string_view>
#include <optional>
#include "QwEpicHandler.h"
#include "QwEpicChannel.h"
#include "Sender.h"
#include "BMWMessages.h"
#include "BMWEpics.h"

enum WaveformType
{
	Sine = 0,
	Ramp
};

namespace BMW
{
	class Coil;

	template<WaveformType WaveType>
	struct WaveformTypeTraits;

	template<>
	struct WaveformTypeTraits<WaveformType::Sine>
	{
		static constexpr std::string_view EPIC_PV_SUFFIX{":SINEWAVE"};
		static constexpr std::string_view WAVE_NAME{"Sine"};
		static constexpr int ENABLE  = 1;
		static constexpr int DISABLE = 0;
	};
	template<>
	struct WaveformTypeTraits<WaveformType::Ramp>
	{
		static constexpr std::string_view EPIC_PV_SUFFIX{":RAMPWAVE"};
		static constexpr std::string_view WAVE_NAME{"Ramp"};
		static constexpr int ENABLE  = 1;
		static constexpr int DISABLE = 0;
	};
	
	template<WaveformType Type>
	class ConcreteWaveform : public BMWEpics<int>
	{
		Coil* parent_;
		Sender<BMWMsg> sender_;
		AtomicEpicsType<int> status_;
	public:
		ConcreteWaveform(Coil* coil, Sender<BMWMsg>);
		ConcreteWaveform(ConcreteWaveform const&);
	
		void Update(int const& data) override;

		void Attach(std::string_view pv);
		bool Enable();
		bool Disable();
		// if input == Type, enable
		// else, disable
		bool Toggle(WaveformType input);

		std::optional<int> GetRemote();
	};

	class Waveform
	{
		template <WaveformType T> using waveType = ConcreteWaveform<T>;
		Coil* parent_;
		Sender<BMWMsg> sender_;
		waveType<WaveformType::Sine> sine_;
		waveType<WaveformType::Ramp> ramp_;
		WaveformType active_;
	public:
		Waveform(Coil* coil, Sender<BMWMsg>);
		void Attach(std::string_view pv);
		void Set(WaveformType input);
		bool SetAndBroadcast(WaveformType input);
		bool Broadcast();
		WaveformType Get() const;

		std::optional<int> GetRemote();
	};


	template<WaveformType Type>
	ConcreteWaveform<Type>::ConcreteWaveform(Coil* coil, Sender<BMWMsg> sender)
	: BMWEpics()
	, parent_(coil)
	, sender_(sender)
	{}

	template<WaveformType Type>
	void ConcreteWaveform<Type>::Attach(std::string_view pv)
	{
		auto constexpr EPIC_PV_SUFFIX = WaveformTypeTraits<Type>::EPIC_PV_SUFFIX;
		AttachChannel(AppendPVSuffix(pv, EPIC_PV_SUFFIX).c_str());
	}

	template<WaveformType Type>
	void ConcreteWaveform<Type>::Update(int const& data)
	{
		status_.Store(data);
		sender_.send(CreateBMWMessage(parent_, BMWMsgtype::Update, Stat, CreateMessage(data)));
	}


	template<WaveformType Type>
	std::optional<int> ConcreteWaveform<Type>::GetRemote()
	{
		if(!GetChannel()) return std::nullopt;
		try {
			auto fut = GetChannel()->GetAsync<int>();
			return std::optional<int>{fut.get()};
		} catch(std::runtime_error const& e) {
			std::string wave_name = std::string(WaveformTypeTraits<Type>::WAVE_NAME);
			std::string err_msg = "Error Getting " + wave_name + " state: " + std::string( e.what() );
 			sender_.send(CreateBMWMessage(parent_, Error, Cycl, CreateMessage(err_msg.c_str())));
			return std::nullopt;
		}
	}

	template<WaveformType Type>
	bool ConcreteWaveform<Type>::Enable()
	{
		if(!GetChannel()) {
			return false;
		}
		auto constexpr ENABLE = WaveformTypeTraits<Type>::ENABLE;
		auto fut = GetChannel()->PutAsync(ENABLE);
		try {
			fut.get();
		} catch(std::runtime_error const& e) {
			std::string wave_name = std::string(WaveformTypeTraits<Type>::WAVE_NAME);
			std::string err_msg = "Error Enabling " + wave_name + " Waveform: " + std::string( e.what() );
 			sender_.send(CreateBMWMessage(parent_, Error, Wave, CreateMessage(err_msg.c_str())));
			return false;
		}
		// TODO: Send to Remex
		return true;
	}

	template<WaveformType Type>
	bool ConcreteWaveform<Type>::Disable()
	{
		if(!GetChannel()) {
			return false;
		}
		auto constexpr DISABLE = WaveformTypeTraits<Type>::DISABLE;
		auto fut = GetChannel()->PutAsync(DISABLE);
		try {
			fut.get();
		} catch(std::runtime_error const& e) {
			std::string wave_name = std::string(WaveformTypeTraits<Type>::WAVE_NAME);
			std::string err_msg = "Error Disabling " + wave_name + "Waveform: " + std::string( e.what() );
 			sender_.send(CreateBMWMessage(parent_, Error, Wave, CreateMessage(err_msg.c_str())));
			return false;
		}
		// TODO: Send to Remex
		return true;
	}
	template<WaveformType Type>
	bool ConcreteWaveform<Type>::Toggle(WaveformType input)
	{
		return (input == Type) ? Enable() : Disable();
	}


	template<WaveformType Type>
	ConcreteWaveform<Type>::ConcreteWaveform(ConcreteWaveform const& other)
	: BMWEpics(other)
	, parent_(other.parent_)
	, sender_(other.sender_)
	{ }

};
