#pragma once
#include <string>
#include <string_view>
#include <array>
using namespace std::string_view_literals;
namespace BMW {

enum class Hall	{A,	C};
enum class TrimCard { BMOD1, BMOD2 };
enum class TrimChan { CHAN0, CHAN1, CHAN2, CHAN3 };
enum class EPIVS_PV { WAVESTATE, FREQUENCY, AMPLITUDE, SINEWAVE, RAMPWAVE, RCRINPUT, TRIGSTATEBTN, TRIGBTN, STOPBTN };
struct Name {
	std::string_view name_;
	constexpr explicit Name(std::string_view name) : name_(name) {}
};
struct Descr {
	std::string_view descr_;
	constexpr explicit Descr(std::string_view descr) : descr_(descr) {}
};
struct ID {
	std::size_t id_;
	constexpr explicit ID(std::size_t id) : id_{id} {}
};
struct Meta
{
	Name name_;
	ID id_;
	TrimCard card_;
	TrimChan chan_;
	Hall hall_;
	Descr descr_;
};

class CoilMetaData
{
	static constexpr std::size_t N_CHANNELS = 16;
	static constexpr std::array MetaData = {
		Meta{Name("MHF1C08H"sv), ID( 0), TrimCard::BMOD1, TrimChan::CHAN0, Hall::A, Descr("1C08 Horizontal Coil"sv)},
		Meta{Name("MHF1C08V"sv), ID( 1), TrimCard::BMOD1, TrimChan::CHAN1, Hall::A, Descr("1C08 Verical Coil"sv)   },
		Meta{Name("MHF1C10H"sv), ID( 2), TrimCard::BMOD1, TrimChan::CHAN2, Hall::A, Descr("1C10 Horizontal Coil"sv)},
		Meta{Name("MHF1C10V"sv), ID( 3), TrimCard::BMOD1, TrimChan::CHAN3, Hall::A, Descr("1C10 Verical Coil"sv)   },
		Meta{Name("Ramp"sv)    , ID( 4), TrimCard::BMOD2, TrimChan::CHAN0, Hall::A, Descr("Hall A Ramp"sv)         },
		Meta{Name("MHF1C02V"sv), ID( 5), TrimCard::BMOD2, TrimChan::CHAN1, Hall::A, Descr("1C02 Horizontal Coil"sv)},
		Meta{Name("MHF1C03H"sv), ID( 6), TrimCard::BMOD2, TrimChan::CHAN2, Hall::A, Descr("1C03 Verical Coil"sv)   },
		Meta{Name("SL20EMod"sv), ID( 7), TrimCard::BMOD2, TrimChan::CHAN3, Hall::A, Descr("Energy Modulation"sv)   },

		Meta{Name("MHF1C08H"sv), ID( 8), TrimCard::BMOD1, TrimChan::CHAN0, Hall::C, Descr("1C08 Horizontal Coil"sv)},
		Meta{Name("MHF1C08V"sv), ID( 9), TrimCard::BMOD1, TrimChan::CHAN1, Hall::C, Descr("1C08 Verical Coil"sv)   },
		Meta{Name("MHF1C10H"sv), ID(10), TrimCard::BMOD1, TrimChan::CHAN2, Hall::C, Descr("1C10 Horizontal Coil"sv)},
		Meta{Name("MHF1C10V"sv), ID(11), TrimCard::BMOD1, TrimChan::CHAN3, Hall::C, Descr("1C10 Verical Coil"sv)   },
		Meta{Name("Ramp"sv)    , ID(12), TrimCard::BMOD2, TrimChan::CHAN0, Hall::C, Descr("Hall C Ramp"sv)         },
		Meta{Name("EMPTY"sv)   , ID(13), TrimCard::BMOD2, TrimChan::CHAN1, Hall::C, Descr("Empty"sv)               },
		Meta{Name("EMPTY"sv)   , ID(14), TrimCard::BMOD2, TrimChan::CHAN2, Hall::C, Descr("Empty"sv)               },
		Meta{Name("SL20EMod"sv), ID(15), TrimCard::BMOD2, TrimChan::CHAN3, Hall::C, Descr("Energy Modulation"sv)   }
	};
};

}; //namespace BMW
