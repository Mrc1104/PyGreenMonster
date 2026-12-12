#include "BMWDataWords.h"
#include "Client.h"
#include "CMsgServer.h"
#include <iostream>
#include <iomanip>

void Set(RemexClient::Client& client, BMW_VAR var, int val)
{
	std::cout << "Press 'Enter' to set " << stringify(var) << " -> " << val << ": ";
	getchar();
	{
		RemexRetVal res = SetBMWValue(&client, var, val);
		std::cout << "var = " << res.var;
		std::cout << " success = " << std::boolalpha << res.success << std::noboolalpha;
		std::cout << " value = " << res.value << '\n';
		std::cout << std::endl;
	}
}

void Read(RemexClient::Client& client, BMW_VAR var)
{
	std::cout << "Press 'Enter' to read " << stringify(var) << ": ";
	getchar();
	{
		RemexRetVal res = GetBMWValue(&client, var);
		std::cout << "var = " << res.var;
		std::cout << " success = " << std::boolalpha << res.success << std::noboolalpha;
		std::cout << " value = " << res.value << '\n';
		std::cout << std::endl;
	}
}
int main()
{
	RemexClient::CMsgHost host{"adaqeb3.jlab.org"};
	RemexClient::CMsgDomain domain{host};
	RemexClient::CMsgPassword password{"MollerCH"};
	RemexClient::CMsgUDL udl{domain, password};
	RemexClient::CMsgServer server(RemexClient::CMsgServerName{}, udl);


	RemexClient::Client client(RemexClient::ClientName{"chROC"}, server.get_handle());

	Set(client, BMW_TRIG_ARMED, 1);
	Read(client, BMW_TRIG_ARMED);
	
	Set(client, BMW_FFB_PAUSED, 1);
	Read(client, BMW_FFB_PAUSED);


	Set(client, BMW_TRIG_ARMED, 0);
	Read(client, BMW_TRIG_ARMED);


	Set(client, BMW_FFB_PAUSED, 0);
	Read(client, BMW_FFB_PAUSED);

}
