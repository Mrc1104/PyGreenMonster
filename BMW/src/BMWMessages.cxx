#include "BMWMessages.h"
#include "Coil.h"
#include <iostream>


BMWMsg CreateBMWMessage(void* coil, BMWMsgtype type, BMWMsgSubSys sys, Message msg)
{
	return BMWMsg{coil, type, sys, msg};
}

void DeleteBMWMessage(BMWMsg* msg)
{
	DeleteMessage(msg->msg);
}

void PrintBMWMsg(BMWMsg* msg)
{
	using namespace BMW;
	if(msg->coil) std::cout << "coil: " << static_cast<Coil*>( msg->coil )->GetName() << '\n';
	std::cout << "msg type: " << stringify(msg->msg_type) << '\n';
	std::cout << "msg sys:  " << stringify(msg->msg_sys) << '\n';
	PrintMessage(&msg->msg);
}



const char* stringify(BMWMsgtype type)
{
	const char* str = "";
	switch(type) {
		case BMWMsgtype::Request: str = "Request"; break;
		case BMWMsgtype::Command: str = "Command"; break;
		case BMWMsgtype::Update : str = "Update" ; break;
		case BMWMsgtype::Error  : str = "Error"  ; break;
		case BMWMsgtype::Ack    : str = "Ack"    ; break;
	}
	return str;
}


const char* stringify(BMWMsgSubSys sys)
{
	const char* str = "";
	switch(sys) {
		case BMWMsgSubSys::Freq: str = "Freq"; break;
		case BMWMsgSubSys::Ampl: str = "Ampl"; break;
		case BMWMsgSubSys::Cycl: str = "Cycl"; break;
		case BMWMsgSubSys::Wave: str = "Wave"; break;
		case BMWMsgSubSys::Trig: str = "Trig"; break;
		case BMWMsgSubSys::Stat: str = "Stat"; break;
		case BMWMsgSubSys::Erro: str = "Erro"; break;
	}
	return str;
}

