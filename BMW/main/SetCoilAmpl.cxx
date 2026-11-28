#include "Status.h"
#include "Cycles.h"
#include "MetaData.h"
#include "Amplitude.h"
#include "Frequency.h"
#include "Waveforms.h"
#include "GlobalEnable.h"
#include "BMWMessages.h"
#include <string>
#include <iostream>
#include <thread>
#include <chrono>

constexpr unsigned conn_wait = 500;

using namespace BMW;


void usage(char const* exe)
{

	auto& meta = MetaData::Instance();

	std::cout << "Usage:\n" << exe << " <Coil> <0:Sine, 1:Ramp: 2:RF> <Ampl>\n";
	std::cout << "Example: ./build/BMW/setcoilAmpl MHF1C08H 1 205\n";
	std::cout << "\n[coils:";
	for(auto& data : meta.Get([](BMW::Meta const& meta) { return meta.hall_ == BMW::Hall::A; })) {
		std::cout << ' ' << data.name_.Get();
	}
	std::cout << "]\n";

	
};


void print_section_header(const char* text)
{
  int box_width = 58;
  int text_len = strlen(text);

  int left_pad = (box_width - text_len) / 2;
  int right_pad = box_width - text_len - left_pad;

  printf("############################################################\n");
  printf("#%*s%s%*s#\n", left_pad, "", text, right_pad, "");
  printf("############################################################\n");
}

Amplitude GetAmplitude(int wave = 0) {
	if(wave == 0) return Amplitude(nullptr, Sender<BMWMsg>(), AmplitudeBounds::Types::SineBounds);
	if(wave == 1) return Amplitude(nullptr, Sender<BMWMsg>(), AmplitudeBounds::Types::RampBounds);
	else return Amplitude(nullptr, Sender<BMWMsg>(), AmplitudeBounds::Types::EnergyBounds);
}
int main(int argc, char** argv)
{
	if(argc != 4) {
		usage(argv[0]);
		return 0;
	}
	auto& meta = MetaData::Instance();
	std::string coil;
	char const* targ_coil = argv[1];
	int wave = std::atoi(argv[2]);
	int targ = std::atoi(argv[3]);
	for(auto& data : meta.Get([targ_coil](Meta const& meta) { return meta.hall_ == BMW::Hall::A && std::string_view(meta.name_.Get()) == std::string_view(targ_coil); })) {
		std::cout << "Requested Coil: " << data.name_.Get() << " (id: " << data.id_.Get() << ")\n";
		coil = data.GetPV();
	}

	print_section_header("Enable Master Switch");
	auto master = MasterSwitch();
	std::this_thread::sleep_for(std::chrono::milliseconds(conn_wait));
	if( master.Enable() == false ) {
		std::cout << "Failed to Enable Beam Mod. Exiting\n";
		return 0;
	}


	print_section_header("Check Coil Status");
	State state(nullptr, Sender<BMWMsg>());
	state.Attach(coil);
	std::this_thread::sleep_for(std::chrono::milliseconds(conn_wait));
	std::cout << "Coil Conn Status = " << state.GetConnStatus() << '\n';
	std::cout << "Coil Status = "      << stringify(state.GetStatus()) << '\n';


	print_section_header("Modify Coil Cycles");
	auto ampl = GetAmplitude(wave);
	ampl.Attach(coil);
	std::this_thread::sleep_for(std::chrono::milliseconds(conn_wait));
	auto curr_value = ampl.GetRemote().value_or(-1);
	std::cout << "Current Value = " <<  curr_value << '\n';

	if(ampl.SetAndBroadcast(targ)) {
		std::cout << "Set Amplitude succeeded\n";
		std::cout << "New Value = " << ampl.GetRemote().value_or(-1) << '\n';
	} else {
		std::cout << "Set Amplitude failed\n";
	} 

	ampl.SetAndBroadcast(curr_value);
	print_section_header("Disable Master Switch");
	if( master.Disable() == false ) {
		std::cout << "Failed to Disable Beam Mod. Exiting\n";
	}

	return 0;
}
