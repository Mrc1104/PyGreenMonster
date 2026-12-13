#include <vector>
#include "Coil.h"
#include "Manager.h"
#include "SuperCycle.h"

int main()
{
	auto& manager = BMW::Manager::Instance();
	std::vector<CoilSettings> settings;

	std::vector<int>    seq_amp1 = { 600, 450, 450, 450, 450, 450, 450, 120}; // crate
    // std::vector<double> seq_amp2 = {0.60,0.45,0.45,0.45,0.45,0.45,0.45,0.12} //epics
	int counter = 0;
	for( auto& coil : manager.GetSpanofCoils() ) {
		settings.push_back(
			CoilSettings::Create(coil, seq_amp1[counter], 10, 80, WaveType::Sine));
			counter++;
	}
	unsigned inter_cycle_wait = 60;

	// Spawn a task

	return 0;
}
