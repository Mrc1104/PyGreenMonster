#pragma once
#include <string_view>
#include <iostream>

#include "Sender.h"
#include "BMWMessages.h"
#include "BMWEpics.h"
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
		static constexpr std::string_view EPIC_PV_SUFFIX{":TRIGSTATEBTN"};
		static constexpr int ENABLE  = 1;
		static constexpr int DISABLE = 0;
	};
	template<>
	struct TrigStateTraits<TrigState::BMWDisable>
	{
		static constexpr std::string_view EPIC_PV_SUFFIX{":STOPBTN"};
		static constexpr int ENABLE  = 1;
		static constexpr int DISABLE = 0;
	};
	template<TrigState State>
	class ConcreteTrigState : public BMWEpics<int>
	{
		Coil* parent_;
		Sender<BMWMsg> sender_;
		AtomicEpicsType<int> value_;
	public:
		ConcreteTrigState(Coil* coil, Sender<BMWMsg>);
		ConcreteTrigState(ConcreteTrigState const&);

		void Attach(std::string_view pv);
		bool Enable();
		bool Disable();
		// if input == State, enable
		// else, disable
		bool Toggle(TrigState input);

		void Update(int const& data) override;
	};


	class TriggerState
	{
		template <TrigState T> using state = ConcreteTrigState<T>;
		state<TrigState::BMWEnable>  enable_;
		state<TrigState::BMWDisable> disable_;
		TrigState active_;
	public:
		TriggerState(Coil* coil, Sender<BMWMsg>);
		TriggerState(TriggerState const& other);

		void Attach(std::string_view pv);
		void Set(TrigState input);
		bool SetAndBroadcast(TrigState input);
		bool Broadcast();
		TrigState Get() const;
	};


	template<TrigState State>
	ConcreteTrigState<State>::ConcreteTrigState(Coil* coil, Sender<BMWMsg> sender)
	: BMWEpics()
	, parent_(coil)
	, sender_(sender)
    , value_(TrigStateTraits<State>::DISABLE)
	{}

	template<TrigState State>
	ConcreteTrigState<State>::ConcreteTrigState(ConcreteTrigState const& other)
	: BMWEpics(other)
	, parent_(other.parent_)
	, sender_(other.sender_)
	{
		value_.Store( other.value_.Load() );
	}

	template<TrigState State>
	void ConcreteTrigState<State>::Attach(std::string_view pv)
	{
		auto constexpr EPIC_PV_SUFFIX = TrigStateTraits<State>::EPIC_PV_SUFFIX;
		AttachChannel(AppendPVSuffix(pv, EPIC_PV_SUFFIX).c_str());
	}

	template<TrigState State>
	bool ConcreteTrigState<State>::Enable()
	{
		if(!GetChannel()) {
			return false;
		}
		auto constexpr ENABLE = TrigStateTraits<State>::ENABLE;
		auto fut = GetChannel()->PutAsync(ENABLE);
		try {
			fut.get();
		} catch(std::runtime_error const& e) {
			std::string err_msg = "Error Enabling Trigger: " + std::string(e.what());
 			sender_.send(CreateBMWMessage(parent_, Error, Trig, CreateMessage(err_msg.c_str())));
			return false;
		}
		// TODO: Send to Remex
		return true;
	}

	template<TrigState State>
	bool ConcreteTrigState<State>::Disable()
	{
		if(!GetChannel()) {
			return false;
		}
		auto constexpr DISABLE = TrigStateTraits<State>::DISABLE;
		auto fut = GetChannel()->PutAsync(DISABLE);
		try {
			fut.get();
		} catch(std::runtime_error const& e) {
			std::string err_msg = "Error Disabling Trigger: " + std::string(e.what());
 			sender_.send(CreateBMWMessage(parent_, Error, Trig, CreateMessage(err_msg.c_str())));
			return false;
		}
		// TODO: Send to Remex
		return true;
	}
	template<TrigState State>
	bool ConcreteTrigState<State>::Toggle(TrigState input)
	{
		return (input == State) ? Enable() : Disable();
	}

	template<TrigState State>
	void ConcreteTrigState<State>::Update(int const& data)
	{
		value_.Store(data);
		sender_.send(CreateBMWMessage(parent_, BMWMsgtype::Update, Trig, CreateMessage(data)));
	}

};
