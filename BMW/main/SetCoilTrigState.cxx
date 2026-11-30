#include "Status.h"
#include "Cycles.h"
#include "MetaData.h"
#include "Amplitude.h"
#include "Frequency.h"
#include "Waveforms.h"
#include "GlobalEnable.h"
#include "TriggerState.h"
#include "BMWMessages.h"
#include <string>
#include <iostream>
#include <thread>
#include <chrono>
#include "Receiver.h"
#include "Sender.h"
#include "InterruptThread.h"

constexpr unsigned conn_wait = 500;

using namespace BMW;


void usage(char const* exe)
{

	auto& meta = MetaData::Instance();

	std::cout << "Usage:\n" << exe << " <Coil>\n";
	std::cout << "Example: ./build/BMW/setcoiltrigstate MHF1C08H\n";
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
	if(argc != 2) {
		usage(argv[0]);
		return 0;
	}
	auto& meta = MetaData::Instance();
	std::string coil;
	char const* targ_coil = argv[1];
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

	Receiver<BMWMsg> tx{};
	Sender<BMWMsg> sender = tx;
	auto worker_  = InterruptThread([&tx]{
		while(true) {
			auto msg = tx.wait_and_pop();
			PrintBMWMsg(&msg);
			DeleteBMWMessage(&msg);
		}
	});


	print_section_header("Check Coil Status");
	State state(nullptr,sender);
	state.Attach(coil);
	std::this_thread::sleep_for(std::chrono::milliseconds(conn_wait));


	print_section_header("Enabling Trigger");
	TriggerState trig(nullptr, sender);
	trig.Attach(coil);
	std::this_thread::sleep_for(std::chrono::milliseconds(conn_wait));


	trig.Broadcast(TrigState::BMWEnable);

	std::this_thread::sleep_for(std::chrono::milliseconds(250));
	do {	
		std::cout << "Press 'q' to Disable trigger and quit...\n";
	} while( getchar() != 'q' );
	worker_.interrupt();


	print_section_header("Disable Master Switch");
	if( master.Disable() == false ) {
		std::cout << "Failed to Disable Beam Mod. Exiting\n";
	}

	return 0;
}
