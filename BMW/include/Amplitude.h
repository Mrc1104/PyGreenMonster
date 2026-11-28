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

enum BMWUnits
{
	V = 0,
	A = 1,
	MeV = 2
};


namespace BMW {
	class Coil;
	class AmplitudeBounds
	{
	public:
		using dataType = double;
		~AmplitudeBounds()                                 = default;
		AmplitudeBounds(AmplitudeBounds const&)            = default;
		AmplitudeBounds& operator=(AmplitudeBounds const&) = default;
		AmplitudeBounds(AmplitudeBounds&&)                 = default;
		AmplitudeBounds& operator=(AmplitudeBounds&&)      = default;

		enum class Types
		{
			SineBounds,
			RampBounds,
			EnergyBounds	
		};
		static AmplitudeBounds	MakeRampBounds();
		static AmplitudeBounds	MakeSineBounds();
		static AmplitudeBounds	MakeRFVernierBounds();

		dataType GetMin() const;
		dataType GetMax() const;
		dataType ClampValue(dataType input);
		BMWUnits GetUnits() const;
	private:
		BMWUnits units_;
		dataType lower_bound_;
		dataType upper_bound_;
		AmplitudeBounds(dataType lower, dataType upper, BMWUnits unit);

	};

	class Amplitude : public BMWEpics<AmplitudeBounds::dataType>
	{
	public:
		static constexpr std::string_view EPIC_PV_SUFFIX{":AMPLITUDE"};
		using dataType = AmplitudeBounds::dataType;
		Amplitude(Coil* coil, Sender<BMWMsg> sender);
		Amplitude(Coil* coil, Sender<BMWMsg> sender, AmplitudeBounds::Types boundtype);
		Amplitude(Amplitude const& other);

		void SetBounds(AmplitudeBounds::Types type);
		void SetSineBounds();
		void SetRampBounds();
		void SetEnergyBounds();

		void Attach(std::string_view pv);
		void Set(dataType input);
		bool Broadcast();
		bool SetAndBroadcast(dataType input);
		dataType Get() const;
		std::optional<dataType> GetRemote();

		void Update(dataType const& data);
	private:
		Coil* parent_;
		Sender<BMWMsg> sender_;
		AmplitudeBounds bounds_;
		AtomicEpicsType<dataType> value_;

	};
};
