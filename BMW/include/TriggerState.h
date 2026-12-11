#pragma once
#include <string_view>
#include <iostream>

#include "Sender.h"
#include "BMWMessages.h"
#include "BMWEpics.h"
#include "ErrorHandling.h"
enum TrigState
{
	BMWEnable  = 0,
	BMWDisable = 1
};
namespace BMW
{
	class Coil;

	template<TrigState State>
	struct TrigStateTraits;

	template<>
	struct TrigStateTraits<TrigState::BMWEnable>
	{
		// Writing a 1 to TRIGSTATEBTN enables the trigger
		static constexpr std::string_view EPIC_PV_SUFFIX{":TRIGSTATEBTN"};
		static constexpr int ENABLE  = 1;
		static constexpr int DISABLE = 0;
	};
	template<>
	struct TrigStateTraits<TrigState::BMWDisable>
	{
		// Writing a 1 to STOPBTN disables the trigger
		static constexpr std::string_view EPIC_PV_SUFFIX{":STOPBTN"};
		static constexpr int ENABLE  = 1;
		static constexpr int DISABLE = 0;
	};
	template<TrigState State>
	class ConcreteTrigState : public BMWEpics<int>
	{
		Coil* parent_;
		Sender<BMWMsg> sender_;

		void WriteAcknowledgement(int status, int data) override;
		void ReadAcknowledgement(int status, int data) override;
	public:
		ConcreteTrigState(Coil* coil, Sender<BMWMsg>);
		ConcreteTrigState(ConcreteTrigState const&);

		void Attach(std::string_view pv);
		void Enable();
		void Disable();
		void Update(int const& data) override;
	};


	class TriggerState
	{
		template <TrigState T> using state = ConcreteTrigState<T>;
		Coil* parent_;
		Sender<BMWMsg> sender_;
		state<TrigState::BMWEnable>  enable_btn_;
		state<TrigState::BMWDisable> disable_btn_;
	public:
		TriggerState(Coil* coil, Sender<BMWMsg>);
		TriggerState(TriggerState const& other);
		void Enable();
		void Disable();

		void Attach(std::string_view pv);
		void Broadcast(TrigState const& state);
		void GetRemote();
	};


	template<TrigState State>
	ConcreteTrigState<State>::ConcreteTrigState(Coil* coil, Sender<BMWMsg> sender)
	: BMWEpics()
	, parent_(coil)
	, sender_(sender)
	{}

	template<TrigState State>
	ConcreteTrigState<State>::ConcreteTrigState(ConcreteTrigState const& other)
	: BMWEpics(other)
	, parent_(other.parent_)
	, sender_(other.sender_)
	{ }

	template<TrigState State>
	void ConcreteTrigState<State>::Attach(std::string_view pv)
	{
		auto constexpr EPIC_PV_SUFFIX = TrigStateTraits<State>::EPIC_PV_SUFFIX;
		AttachChannel(AppendPVSuffix(pv, EPIC_PV_SUFFIX).c_str());
	}

	template<TrigState State>
	void ConcreteTrigState<State>::Enable()
	{
		auto constexpr val = TrigStateTraits<State>::ENABLE;
		Broadcast(val);
	}

	template<TrigState State>
	void ConcreteTrigState<State>::Disable()
	{
		auto constexpr val = TrigStateTraits<State>::DISABLE;
		Broadcast(val);
	}
	template<TrigState State>
	void ConcreteTrigState<State>::Update(int const& data)
	{
		if( data == TrigStateTraits<State>::ENABLE ) {
			sender_.send(CreateBMWMessage(parent_, BMWMsgtype::Update, Trig, CreateMessage(static_cast<int>(State))));
		}
	}

	template<TrigState State>
	void ConcreteTrigState<State>::WriteAcknowledgement(int status, int data)
	{
		if( data == TrigStateTraits<State>::ENABLE ) {
			AsyncCallbackHandler(parent_, sender_, Trig, status, static_cast<int>(State), "Write Ack: ");
		}
	}

	template<TrigState State>
	void ConcreteTrigState<State>::ReadAcknowledgement(int status, int data)
	{
		if( data == TrigStateTraits<State>::ENABLE ) {
			AsyncCallbackHandler(parent_, sender_, Trig, status, static_cast<int>(State), "Read Ack: ");
		}
	}

};
