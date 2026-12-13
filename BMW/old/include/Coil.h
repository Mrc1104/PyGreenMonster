#pragma once
#include "Waveforms.h"

namespace BMW
{
/*
*/

	class Coil
	{
		// CoilState coil_state_{};
		WaveformType wf_type_{WaveformType::Sine};
		Frequency freq_{};
		Ampl ampl_{};
		using freqType = Frequency::dataType;
		using amplType = Ampl::dataType;
	public:
		// CoilState GetState() const;
		WaveformType GetWaveform() const;
		freqType GetFreq() const;
		amplType GetAmpl() const;

		void SetWaveform(WaveformType waveform);
		// void SetFreq();
		//void SetAmpl();
		
	};


};
