#include "Coil.h"

using namespace BMW;

Coil::Coil(Meta const& meta)
: meta_(meta)
, ampl_(meta.GetPV())
, freq_(meta.GetPV())
, cycl_(meta.GetPV())
, wave_(meta.GetPV())
, stat_(meta.GetPV()) { }

const char* Coil::GetName() const    { return meta_.name_.Get(); }
int Coil::GetID()           const    { return meta_.id_.Get();   }
Modtype Coil::GetModType()  const    { return meta_.mod_;  }
bool Coil::isEnergyModulator() const { return GetModType() == Modtype::BMWEnergy; }


void Coil::SetAmplitude(double const input, PutCallback callback)
{
	ampl_.PutAsync(input, callback);
}
void Coil::SetWaveform(WaveType const input, PutCallback callback)
{
	wave_.PutAsync(input, callback);
}
void Coil::SetFrequency(double const input, PutCallback callback)
{
	freq_.PutAsync(input, callback);
}
void Coil::SetCycles(std::size_t const input, PutCallback callback)
{
	cycl_.PutAsync(input, callback);
}
void Coil::SetTriggerState(TriggerStat const input, PutCallback callback)
{
	stat_.PutAsync(input, callback);
}

void Coil::GetAmplitude(GetCallback<double> callback)
{
	ampl_.GetAsync(callback);
}
void Coil::GetWave(GetCallback<WaveType> callback)
{
	wave_.GetAsync(callback);
}
void Coil::GetFrequency(GetCallback<double> callback)
{
	freq_.GetAsync(callback);
}
void Coil::GetCycles(GetCallback<std::size_t> callback)
{
	cycl_.GetAsync(callback);
}
void Coil::GetTriggerState(GetCallback<CoilState> callback)
{
	stat_.GetAsync(callback);
}
