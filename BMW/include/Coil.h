#pragma once
#include "MetaData.h"
#include "Parameter.h"
#include <functional>

namespace BMW
{
	class Coil
	{
		Meta meta_;
    	CoilParameter<BMWParams::Amplitude> ampl_;
    	CoilParameter<BMWParams::Frequency> freq_;
    	CoilParameter<BMWParams::Cycles>    cycl_;
    	CoilParameter<BMWParams::Waveform>  wave_;
    	CoilParameter<BMWParams::State>     stat_;
	public:
    	using PutCallback = std::function<void(int status)>;
		template<typename valueType>
    	using GetCallback = std::function<void(int status, valueType value)>;
		
		Coil(Meta const& meta);
		
		const char* GetName() const;
		int GetID() const;
		Modtype GetModType() const;
		bool isEnergyModulator() const;

		void SetAmplitude(double const input, PutCallback callback);
		void SetWaveform(WaveType const input, PutCallback callback);
		void SetFrequency(double const input, PutCallback callback);
		void SetCycles(std::size_t const input, PutCallback callback);
		void SetTriggerState(TriggerStat const state, PutCallback callback);

		void GetAmplitude(GetCallback<double> callback);
		void GetWave(GetCallback<WaveType> callback);
		void GetFrequency(GetCallback<double> callback);
		void GetCycles(GetCallback<std::size_t> callback);
		void GetTriggerState(GetCallback<CoilState> callback);

	};

};
