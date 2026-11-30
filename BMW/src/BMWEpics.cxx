#include "BMWEpics.h"

using namespace BMW;

std::string BMW::AppendPVSuffix(std::string_view pv, std::string_view suffix)
{
	if(pv.find(suffix) == std::string_view::npos) {
		return std::string(pv) + std::string(suffix);
	}
	return std::string(pv);
}


const char* BMW::ParseEpicsError(int status) noexcept
{
	return ::ca_message(status);
}
