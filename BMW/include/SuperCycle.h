#pragma once
#include "InterruptThread.h"
#include <vector>
#include <condition_variable>
#include <mutex>
#include "Parameter.h"

namespace BMW {
class Coil;
};
class SuperCycle;
enum SupCycleState
{
	OFF,
	CONFIG,
	ARM,
	START,
	RUNNING,
	IDLE
};

struct CoilSettings
{

	static CoilSettings Create(BMW::Coil& coil, double ampl, double freq, std::size_t cycles, WaveType waveform);
private:
	CoilSettings(BMW::Coil& c, double a, double f, std::size_t cyc, WaveType wf);
	BMW::Coil* coil;
	double ampl;
	double freq;
	std::size_t cycles;
	WaveType waveform;

	friend SuperCycle;
};



class SuperCycle
{
	void InitializeCoils();

	std::vector<CoilSettings> settings;
	SupCycleState state_;
	mutable std::mutex mut;
	std::condition_variable_any cond;
	InterruptThread worker_;

	void Run();
	void StateMachine();
	void CheckPermissions();
	void Configure();
	void ToggleTrigger(BMW::Coil* coil, TriggerStat stat);
	void ToggleAllTrigger(TriggerStat stat);
	void LoadConfigToCrates();
	void ToggleFFB();
public:
	SuperCycle();
	~SuperCycle();
	void Start(std::vector<CoilSettings> coil_set);

};
