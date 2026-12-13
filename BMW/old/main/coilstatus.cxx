#include <iostream>
#include <chrono>
#include <thread>
#include "CoilStatus.h"
#include "QwEpicHandler.h"
#include "QwEpicChannel.h"

int main()
{
    auto& epics = EpicHandler::Instance();
	BMW::CoilState coil("BMOD1:CHAN0");
    std::this_thread::sleep_for(std::chrono::seconds(1));
    epics.GetStatus(1);
    epics.CheckConnection();
    auto start = std::chrono::high_resolution_clock::now();
    auto fut = coil.Request();
    auto val = fut.get();
    auto end = std::chrono::high_resolution_clock::now();
    auto dur = std::chrono::duration_cast<std::chrono::microseconds>( end - start ).count();
    std::cout << "Received (" << val << ") in (" << dur << ") [us]" << std::endl;
}
