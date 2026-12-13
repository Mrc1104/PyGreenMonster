#pragma once
#include "InterruptThread.h"
#include "BMWMessages.h"
#include "Receiver.h"
#include "Sender.h"

#include "GlobalEnable.h"
#include "MetaData.h"
#include <vector>
#include <span>
namespace BMW
{
	class Coil;
	class Manager
	{
		class CoilMemManager
		{
			std::size_t items_;
			BMW::Coil* coils_;
		public:
			CoilMemManager();
			~CoilMemManager();
			CoilMemManager(CoilMemManager const&) = delete;
			CoilMemManager(CoilMemManager&&) = delete;
			CoilMemManager& operator=(CoilMemManager const&) = delete;
			CoilMemManager& operator=(CoilMemManager&&) = delete;

	    	Coil* GetListofCoils(std::size_t& size);
			std::span<Coil> GetSpanofCoils();
		};

		// How We communicate with Python
		Receiver<BMWMsg> outgoing_; // Python receives msgs with this
		Sender<BMWMsg>   sender_;   // We send Python Msgs with this
		
		// How Python Communicates with us
		Receiver<BMWMsg> incoming_;        // we receve msgs with this
		Sender<BMWMsg>   incoming_sender_; // Python sends us msgs with this
		

		// Global BMOD Enable / Disable
		MasterSwitch enable_switch_;
		CoilMemManager mem_coils_;

		// Worker thread
		InterruptThread worker_;

		Manager();
		~Manager();
	public:
		static Manager& Instance();
		Manager(Manager const&) = delete;
		Manager& operator=(Manager const&) = delete;
		Manager(Manager&&) = delete;
		Manager& operator=(Manager&&) = delete;

		Receiver<BMWMsg>* GetOutgoing();
		Sender<BMWMsg>*   GetIncoming();
		void CleanUp();

	    Coil* GetListofCoils(std::size_t& size);
		std::span<Coil> GetSpanofCoils();
	};
};

extern "C"
{
	void BMWShutdown();
	typedef void* BMWReceiver;
	BMWReceiver	GetBMWReceiver();
	bool CheckForMsg(BMWReceiver receiver, BMWMsg* msg);

	typedef void* BMWSender;
	BMWSender GetBMWSender();
	void SendMsg(BMWSender sender, BMWMsg* msg);
};;
