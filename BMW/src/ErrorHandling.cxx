#include "ErrorHandling.h"
#include <string_view>

std::string CoilErrorCat(std::string_view n, int i, Modtype m, std::string_view msg)
{
	return "Coil: " + std::string(n) + ", id: " + std::to_string(i) + ", mod: " + BMW::stringify(m)
	        + ", what: " + std::string(msg);
}

std::string TimeoutErrorCat(int time, std::string_view msg)
{
	return  std::string(msg) + ", timeout after " + std::to_string(time) + " [sec]";
}

CoilError::CoilError(std::string coil, int id, Modtype modtype, std::string const& msg)
: SuperCycleError(CoilErrorCat(coil, id, modtype, msg))
, name(std::move(coil))
, id(id)
, mod(modtype)
{

}
const char* CoilError::coil_name() const noexcept
{
	return name.c_str();
}
int CoilError::coil_id() const noexcept
{
	return id;
}

Modtype CoilError::coil_mod() const noexcept
{
	return mod;
}


TimeoutError::TimeoutError(int timeout_s, const std::string& msg)
: SuperCycleError(TimeoutErrorCat(timeout_s, msg))
, timeout_sec(timeout_s) {}


int TimeoutError::timout_time() const noexcept
{
	return timeout_sec;
}



CoilTimeoutError::CoilTimeoutError(std::string coil, int id, Modtype modtype, int timeout, std::string const& msg)
: SuperCycleError(CoilErrorCat(coil, id, modtype, msg) + TimeoutErrorCat(timeout,""))
, CoilError(coil, id, modtype, msg)
, TimeoutError(timeout, msg)
{

}
