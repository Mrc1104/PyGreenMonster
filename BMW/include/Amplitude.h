#pragma once
#include "Waveforms.h"
#include "QwEpicChannel.h"
#include "QwEpicHandler.h"
#include "QwAtomicEpicTypes.h"
#include <string_view>
#include <iostream>
#include <optional>
#include <algorithm>
#include "Sender.h"
#include "BMWMessages.h"
#include "BMWEpics.h"


namespace BMW {
	class Coil;

	class BaseAmplitude
	{
	public:
		static constexpr std::string_view EPIC_PV_SUFFIX{":AMPLITUDE"};
		using dataType = double;
		virtual ~BaseAmplitude() = default;
		virtual std::unique_ptr<BaseAmplitude> Clone() const = 0;
		virtual void Attach(std::string_view pv) = 0;
		virtual void Set(dataType input) = 0;
		virtual dataType Get() const = 0;
		virtual bool Broadcast() = 0;
		virtual bool SetAndBroadcast(dataType input) = 0;
		virtual std::optional<dataType> GetRemote() = 0;
	};

	struct RampBounds
	{
		// Units [V]
		static constexpr std::string_view units_ = "V";
		static constexpr double lower_bound_ = 0.0;
		static constexpr double upper_bound_ = 1.0;
	};
	struct SineBounds
	{
		// Units [Amps]
		static constexpr std::string_view units_ = "A";
		static constexpr double lower_bound_ = -0.500;
		static constexpr double upper_bound_ = +0.500;
	};
	struct RFVernierBounds
	{
		// Units [MeV]
		static constexpr std::string_view units_ = "MeV";
		static constexpr double lower_bound_ = -0.178;
		static constexpr double upper_bound_ = +0.178;
	};


	template<typename Bounds>
	class WaveAmplitude : public BaseAmplitude, public BMWEpics<double>
	{
	public:
		using dataType = BaseAmplitude::dataType;
		static constexpr dataType lower_bound_ = Bounds::lower_bound_;
		static constexpr dataType upper_bound_ = Bounds::upper_bound_;
		WaveAmplitude(Coil* coil, Sender<BMWMsg>);
		WaveAmplitude(WaveAmplitude const& other);

		std::unique_ptr<BaseAmplitude> Clone() const override;
		void Attach(std::string_view pv) override;
		void Set(dataType input) override;
		bool Broadcast() override;
		bool SetAndBroadcast(dataType input) override;
		dataType Get() const override;
		std::optional<dataType> GetRemote() override;

		void Update(dataType const& data) override;

	private:
		Coil* parent_;
		Sender<BMWMsg> sender_;
		AtomicEpicsType<dataType> value_{Bounds::lower_bound_};
	};

	class Amplitude : public BaseAmplitude
	{
		// Look into placement new
		std::unique_ptr<BaseAmplitude> ptr_;
	public:
		using dataType = BaseAmplitude::dataType;

		Amplitude(Coil* coil, Sender<BMWMsg>);
		Amplitude(Amplitude const& other);
		Amplitude& operator=(Amplitude const& other);
		Amplitude(Amplitude && other) noexcept = default;
		Amplitude& operator=(Amplitude && other) noexcept = default;

		template<typename T> Amplitude(T&& ampl);
		std::unique_ptr<BaseAmplitude> Clone() const;


		void Attach(std::string_view pv) override;
		void Set(dataType input) override;
		dataType Get() const override;
		bool Broadcast() override;
		bool SetAndBroadcast(dataType input) override;
		std::optional<dataType> GetRemote() override;
	};

	template<typename Bounds>
	std::unique_ptr<BaseAmplitude> WaveAmplitude<Bounds>::Clone() const
	{
		return std::make_unique<WaveAmplitude<Bounds>>( *this );
	}
	
	template<typename Bounds>
	WaveAmplitude<Bounds>::WaveAmplitude(Coil* coil, Sender<BMWMsg> sender)
	: BMWEpics()
	, parent_{coil}
	, sender_{sender} {}

	template<typename Bounds>
	WaveAmplitude<Bounds>::WaveAmplitude(WaveAmplitude const& other)
	: BMWEpics(other)
	, parent_(other.parent_)
	, sender_(other.sender_)
	{
		value_.Store(other.value_.Load());
	}

	template<typename Bounds>
	void WaveAmplitude<Bounds>::Update(dataType const& data)
	{
		value_.Store(data);
 		sender_.send(CreateBMWMessage(parent_, BMWMsgtype::Update, Ampl, CreateMessage(data)));
	}

	template<typename Bounds>
	void WaveAmplitude<Bounds>::Attach(std::string_view pv)
	{
		AttachChannel(AppendPVSuffix(pv, EPIC_PV_SUFFIX).c_str());
	}
	
	template<typename Bounds>
	void WaveAmplitude<Bounds>::Set(dataType input)
	{
		value_.Store( std::clamp(input, Bounds::lower_bound_, Bounds::upper_bound_) );
	}
	
	template<typename Bounds>
	bool WaveAmplitude<Bounds>::Broadcast()
	{
		if(!GetChannel()) {
			return false;
		}
		auto fut = GetChannel()->PutAsync(value_.Load());
		try {
			fut.get();
		} catch(std::runtime_error const& e) {
			std::string err_msg = "Error Setting Amplitude: "  + std::string( e.what() );
 			sender_.send(CreateBMWMessage(parent_, Error, Ampl, CreateMessage(err_msg.c_str())));
			return false;
		}
		// TODO: Send to Remex
		return true;
	}
	template<typename Bounds>
	bool WaveAmplitude<Bounds>::SetAndBroadcast(dataType input)
	{
		Set(input);
		return Broadcast();
	}

	template<typename Bounds>
	typename WaveAmplitude<Bounds>::dataType WaveAmplitude<Bounds>::Get() const { return value_.Load(); }

	template<typename Bounds>
	std::optional<typename WaveAmplitude<Bounds>::dataType> WaveAmplitude<Bounds>::GetRemote()
	{
		if(!GetChannel()) return std::nullopt;
		try {
			auto fut = GetChannel()->GetAsync<int>();
			return std::optional<int>{fut.get()};
		} catch(std::runtime_error const& e) {
			std::string err_msg = "Error Reading Amplitude: "  + std::string( e.what() );
 			sender_.send(CreateBMWMessage(parent_, Error, Ampl, CreateMessage(err_msg.c_str())));
			return std::nullopt;
		}
	}


	template<typename T>
	Amplitude::Amplitude(T&& ampl) : ptr_(std::make_unique<std::decay_t<T>>(std::forward<T>(ampl))) { }


	using RampAmplitude = WaveAmplitude<RampBounds>;
	using SineAmplitude = WaveAmplitude<SineBounds>;
	using RFVernierAmplitude = WaveAmplitude<RFVernierBounds>;
}; // namespace BMW

