#pragma once

#include "Sender.h"
#include "BMWMessages.h"
#include "BMWEpics.h"
#include <string_view>
#include <string>
#include <stdexcept>
#include "MetaData.h"

namespace BMW
{
	class Coil;

	template<typename T>
	void AsyncCallbackHandler(Coil* coil, Sender<BMWMsg> sender, BMWMsgSubSys sys, int status, T const& data, std::string_view opt_msg = std::string_view{}){
		if( status != ECA_NORMAL ) {
			std::string msg = std::string(opt_msg) + std::string(ParseEpicsError(status));
			sender.send(
					CreateBMWMessage(coil, BMWMsgtype::Error, sys, CreateMessage(msg.c_str())) );
		} else {
			sender.send(
					CreateBMWMessage(coil, BMWMsgtype::Ack, sys, CreateMessage(data)) );
		}
	}
};


class SuperCycleError : public std::runtime_error
{
public:
	using std::runtime_error::runtime_error;
};

class TimeoutError : virtual public SuperCycleError
{
public:
	TimeoutError(int timeout_s, const std::string& msg);
	int timout_time() const noexcept;
private:
	int timeout_sec;
};


class CoilError : virtual public SuperCycleError
{
public:
	CoilError(std::string coil, int id, Modtype modtype, std::string const& msg);
	const char* coil_name() const noexcept;
	int coil_id() const noexcept;
	Modtype coil_mod() const noexcept;
private:
	std::string name;
	int id;
	Modtype mod;
};

class CoilTimeoutError : public CoilError, public TimeoutError
{
public:
	CoilTimeoutError(std::string coil, int id, Modtype modtype, int timeout, std::string const& msg);
};
