#include "BMWMessages.h"
#include "Receiver.h"
#include "Sender.h"
#include <iostream>
#include <thread>
#include <atomic>

std::atomic<bool> done{false};

int main()
{
	Receiver<int> outgoing;
	Sender<int>   sender(outgoing);

	auto th_rec = std::thread([&outgoing]{
		while(!done) {
			std::this_thread::sleep_for(std::chrono::seconds(1));
			int msg(-1);
			if( outgoing.try_and_pop(msg) ) {
				std::cout << "Msg Received: " << msg << '\n';
			} else {
				std::cout << "Msg not received\n";
			}
		}
	});

	std::cout << "insert any number\n";

	int msg;
	while(std::cin >> msg) {
		sender.send(msg);
	}

	done = true;	
	th_rec.join();



	return 0;
}
