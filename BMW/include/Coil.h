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
#include "TrigStateController.h"

namespace BMW
{
	class Coil
	{
		Meta const& meta_;
		Sender<BMWMsg> sender_;
		// State state_;
		Waveform wave_;
		Amplitude ampl_;
		Cycles cycles_;
		Frequency freq_;
		// TriggerState trig_;
		TrigStateController trig_state_;

		bool isEnergyModulator() const;
	public:
		Coil(Meta const& meta, Sender<BMWMsg> sender);
		Coil(Meta&& meta) = delete;
		Coil(Coil const&) = default;
		Coil& operator=(Coil const&) = default;
		~Coil();
		void SetAmplitude(double const input);
		void SetWave(WaveformType const input);
		void SetFrequency(double const input);
		void SetCycles(std::size_t const input);
		void SetTriggerState(TrigState const state);

		void SetAmplitude(Message& msg);
		void SetWave(Message& msg);
		void SetFrequency(Message& msg);
		void SetCycles(Message& msg);
		void SetTriggerState(Message& msg);

		void RequestAmplitude();
		void RequestWave();
		void RequestFrequency();
		void RequestCycles();
		void RequestTriggerState();
		void RequestStatus();

		const char* GetName() const;
		int GetID() const;
		Modtype GetModType() const;
	};

};
