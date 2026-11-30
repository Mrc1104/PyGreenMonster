#pragma once

#include "Sender.h"
#include "BMWMessages.h"
#include "BMWEpics.h"
#include <string_view>
#include <string>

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
