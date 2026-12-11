#pragma once
#include <string_view>
#include <optional>
#include "QwEpicHandler.h"
#include "QwEpicChannel.h"
#include "Sender.h"
#include "BMWMessages.h"
#include "BMWEpics.h"
#include "ErrorHandling.h"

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
		// adaq1 does not have write access to Ramp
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

		void WriteAcknowledgement(int status, int data) override;
		void ReadAcknowledgement(int status, int data) override;
	public:
		ConcreteWaveform(Coil* coil, Sender<BMWMsg>);
		ConcreteWaveform(ConcreteWaveform const&);
	
		void Update(int const& data) override;
		void Attach(std::string_view pv);

		void Enable();
		void Disable();
	};

	class Waveform
	{
		template <WaveformType T> using waveType = ConcreteWaveform<T>;
		Coil* parent_;
		Sender<BMWMsg> sender_;
		waveType<WaveformType::Sine> sine_;
		waveType<WaveformType::Ramp> ramp_;
	public:
		Waveform(Coil* coil, Sender<BMWMsg>);
		void Attach(std::string_view pv);
		void Broadcast(WaveformType const& wave);
		void GetRemote();

		void Enable();
		void Disable();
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
		if( data == WaveformTypeTraits<Type>::ENABLE ) {
			sender_.send(CreateBMWMessage(parent_, BMWMsgtype::Update, Wave, CreateMessage(static_cast<int>(Type))));
		}
	}

	template<WaveformType Type>
	void ConcreteWaveform<Type>::Enable()
	{
		auto constexpr val = WaveformTypeTraits<Type>::ENABLE;
		Broadcast(val);
	}

	template<WaveformType Type>
	void ConcreteWaveform<Type>::Disable()
	{
		auto constexpr val = WaveformTypeTraits<Type>::DISABLE;
		Broadcast(val);
	}

	template<WaveformType Type>
	ConcreteWaveform<Type>::ConcreteWaveform(ConcreteWaveform const& other)
	: BMWEpics(other)
	, parent_(other.parent_)
	, sender_(other.sender_)
	{ }

	template<WaveformType Type>
	void ConcreteWaveform<Type>::WriteAcknowledgement(int status, int data)
	{
		AsyncCallbackHandler(parent_, sender_, Wave, status, data, "Write Ack: ");
		if( data == WaveformTypeTraits<Type>::ENABLE ) {
			AsyncCallbackHandler(parent_, sender_, Wave, status, static_cast<int>(data), "Write Ack: ");
		}
	}

	template<WaveformType Type>
	void ConcreteWaveform<Type>::ReadAcknowledgement(int status, int data)
	{
		AsyncCallbackHandler(parent_, sender_, Wave, status, data, "Write Ack: ");
		if( data == WaveformTypeTraits<Type>::ENABLE ) {
			AsyncCallbackHandler(parent_, sender_, Wave, status, static_cast<int>(data), "Read Ack: ");
		}
	}

};
