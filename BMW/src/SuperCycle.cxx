#include "SuperCycle.h"
#include "AckTracker.h"
#include "Interrupt.h"
#include <algorithm>
#include <mutex>
#include <array>
#include <chrono>
#include "Coil.h"
#include "ErrorHandling.h"

using namespace BMW;

CoilSettings::CoilSettings(Coil& c, double a, double f, std::size_t cyc, WaveType wf)
: coil(&c), ampl(a), freq(f), cycles(cyc), waveform(wf) {}

CoilSettings CoilSettings::Create(Coil& coil, double ampl, double freq, std::size_t cycles, WaveType waveform)
{
	double cl_ampl = ampl;
	if( coil.isEnergyModulator() ) {
		cl_ampl = BMWParamTraits<BMWParams::EnergyAmplitude>::Clamp(ampl);
	} else if( waveform == WaveType::Sine ) {
		cl_ampl = BMWParamTraits<BMWParams::SineAmplitude>::Clamp(ampl);
	} else if( waveform == WaveType::Ramp ) {
		cl_ampl = BMWParamTraits<BMWParams::RampAmplitude>::Clamp(ampl);
	}

	double cl_freq = BMWParamTraits<BMWParams::Frequency>::Clamp(freq);
	double cl_cycles = BMWParamTraits<BMWParams::Cycles>::Clamp(cycles);;

	return CoilSettings(coil, cl_ampl, cl_freq, cl_cycles, waveform);
}

SuperCycle::SuperCycle()
: worker_{}
, settings{}
, state_{SupCycleState::OFF}
{
}

SuperCycle::~SuperCycle()
{
	if( worker_.joinable() ) {
		worker_.interrupt();
		worker_.join();
	}
}

void SuperCycle::Configure()
{
	AckTracker tracker;
	for(auto& [coil, amp, freq, cyc, wave] : settings) {
		interruption_point();
		coil->SetWaveform(wave , tracker.expect());
		coil->SetAmplitude(amp , tracker.expect());
		coil->SetFrequency(freq, tracker.expect());
		coil->SetCycles(cyc    , tracker.expect());
	}
	bool ok = tracker.wait([](auto& cond, auto& lk, auto pred) {
				interruptible_wait(cond, lk, pred);
			});
	if( !ok ) {
		throw SuperCycleError("Error while Configuring Triggers");
	}
	return;
}

void SuperCycle::ToggleTrigger(Coil* coil, TriggerStat stat)
{ 
	using namespace std::chrono_literals;
	using std::chrono::steady_clock;

	{
		// Set trigger and wait for a response
		AckTracker tracker;
		for(auto& setting : settings) {
			interruption_point();
			coil->SetTriggerState(stat, tracker.expect());
		}
		bool ok = tracker.wait([](auto& cond, auto& lk, auto pred) {
					interruptible_wait(cond, lk, pred);
				  });
		if(!ok) throw CoilError(coil->GetName(), coil->GetID(), coil->GetModType(), "Failed to toggle trigger");
	}


	CoilState coil_state = (stat == TriggerStat::Enable)
						   ? CoilState::Trigger
						   : CoilState::Config;

	auto const poll_rate  = 100ms;
	auto const deadline   = steady_clock::now() + 30s;
	std::mutex sleep_mut;
	std::condition_variable_any sleep_cond;
	while( true )
	{	
		interruption_point();
		AckTracker tracker;
		for(auto& setting : settings) {
			interruption_point();
			coil->GetTriggerState(tracker.check(coil_state));
		}
		bool ok = tracker.wait([](auto& cond, auto& lk, auto pred) {
					interruptible_wait(cond, lk, pred);
				  });
		if(ok) break;

		auto const now = steady_clock::now();
		if( now >= deadline ) throw TimeoutError(30, "Timeout Toggling Trigger");
		auto const next_poll = std::min(now+poll_rate, deadline);
		std::unique_lock<std::mutex> lk(sleep_mut);
		interruptible_wait_until(sleep_cond, lk, next_poll, []{return false;});
	}
	return;
}

void SuperCycle::CheckPermissions()
{
	return ;
}
void SuperCycle::ToggleAllTrigger(TriggerStat stat)
{
	
	using namespace std::chrono_literals;
	using std::chrono::steady_clock;

	{
		// Set trigger and wait for a response
		AckTracker tracker;
		for( auto& setting : settings) {
			interruption_point();
			setting.coil->SetTriggerState(stat, tracker.expect());
		}
		bool ok = tracker.wait([](auto& cond, auto& lk, auto pred) {
					interruptible_wait(cond, lk, pred);
				  });
		throw SuperCycleError("Error while Toggling Triggers");
	}


	auto const poll_rate  = 100ms;
	CoilState coil_state = (stat == TriggerStat::Enable)
						   ? CoilState::Trigger
						   : CoilState::Config;

	auto const deadline   = steady_clock::now() + 30s;
	std::mutex sleep_mut;
	std::condition_variable_any sleep_cond;
	std::array<bool, 8> ready_status;
	ready_status.fill(true);
	for( std::size_t i = 0; i < settings.size(); i++) {
		ready_status[i] = false;
	}

    auto all_ready = [&]() {
        return std::all_of(ready_status.begin(), ready_status.end(), [](bool b) { return b; });
    };
	while(!all_ready()) {
		std::array<AckTracker,8> trackers;
		for( std::size_t i = 0; i < settings.size(); i++) {
			if( ready_status[i] ) continue;
			interruption_point();
			settings[i].coil->GetTriggerState(trackers[i].check(coil_state));
		}

		for( std::size_t i = 0; i < settings.size(); i++) {
			if( ready_status[i] ) continue;
			interruption_point();
			ready_status[i] = trackers[i].wait([](auto& cond, auto& lk, auto pred) {
									interruptible_wait(cond, lk, pred);
				  			 });
		}
		if( all_ready() ) break;

		auto const now = steady_clock::now();
		if( now >= deadline ) throw TimeoutError(30, "Timeout Toggling Trigger");

		auto const next_poll = std::min(now+poll_rate, deadline);
		std::unique_lock<std::mutex> lk(sleep_mut);
		interruptible_wait_until(sleep_cond, lk, next_poll, []{return false;});
	}
	return;
}



void SuperCycle::Start(std::vector<CoilSettings> coil_set)
{
	settings = std::move(coil_set);
	state_   = SupCycleState::OFF;
	worker_  = InterruptThread(&SuperCycle::Run, this);	
}

void SuperCycle::Run()
{
	try{
		StateMachine();
	} catch( .. ) {}

}


void SuperCycle::StateMachine()
{
	while(true) {
		switch( state_ ) {
			case OFF:
				CheckPermissions();
				ToggleAllTrigger(TriggerStat::Disable);
				state_= SupCycleState::CONFIG;
			case CONFIG:
				Configure();
				state_ = SupCycleState::ARM;
				break;
			case ARM:
				LoadConfigToCrates();
		};
	}
};

void SuperCycle::LoadConfigToCrates()
{
	// Where we do the remx calls
	
	// 1) Read Helicity Information from EPICS
	// double bmw_phase_num = hel / freq;
	// double trig_lenght = max_period / bmw_freq + 3

}
