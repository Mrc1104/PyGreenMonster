#pragma once
#include "MetaData.h"
#include "Waveforms.h"
#include "Cycles.h"
#include "Status.h"
#include "Frequency.h"
#include "Amplitude.h"
#include "TriggerState.h"
#include "Sender.h"
#include "BMWMessages.h"

namespace BMW
{
	class Coil
	{
		State state_{this};
		Waveform wave_{};
		Amplitude ampl_{};
		Cycles cycles_{};
		Frequency freq_{};
		TriggerState trig_{};
		Sender<BMWMsg> sender_;
		Meta const& meta_;

		bool isEnergyModulator() const;
	public:
		Coil(Meta const& meta, Sender<BMWMsg> sender);
		Coil(Meta&& meta) = delete;
		Coil(Coil const&) = default;
		Coil& operator=(Coil const&) = default;
		~Coil();
		bool SetAmplitude(double const input);
		bool SetWave(WaveformType const input);
		bool SetFrequency(double const input);
		bool SetCycles(std::size_t const input);
		bool SetTriggerState(TrigState const state);

		const char* GetName() const;
		int GetID() const;
		Modtype GetModType() const;
		Status GetStatus() const;
	};

};
