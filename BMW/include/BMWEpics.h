#pragma once
#include "QwEpicHandler.h"
#include "QwEpicChannel.h"
#include "QwObserver.h"
#include "BMWMessages.h"

#include <string>
#include <string_view>

namespace BMW
{
	std::string AppendPVSuffix(std::string_view pv, std::string_view suffix);
	const char* ParseEpicsError(int status) noexcept;

	template<typename T>
	class BMWEpics : public EPICSObserver<T>
	{
		EpicChannel* channel_{nullptr};
		virtual void WriteAcknowledgement(int status, T data) = 0;
		virtual void ReadAcknowledgement(int status, T data) = 0;
		virtual T Validate(T const& data);
	public:
		BMWEpics() = default;
		virtual ~BMWEpics();
		BMWEpics(BMWEpics const& other) noexcept;
		BMWEpics& operator=(BMWEpics const& other) noexcept;
		BMWEpics(BMWEpics&&) = delete;
		BMWEpics& operator=(BMWEpics&&) = delete;

		void Broadcast(T const& data);
		void GetRemote();
		virtual void Update(T const& data) = 0;

		EpicChannel* GetChannel() const;
		void AttachChannel(const char* pv);
	};

	template<typename T>
	void BMWEpics<T>::Broadcast(T const& data)
	{
		if(channel_) {
			T validated = Validate(data);
			channel_->PutAsync(data, [this, validated](int status){
				this->WriteAcknowledgement(status, validated);
			});
		}
	}

	template<typename T>
	void BMWEpics<T>::GetRemote()
	{
		if(channel_) {
			channel_->template GetAsync<T>([this](int status, T data){
				this->ReadAcknowledgement(status, data);
			});
		}
	}

	template<typename T>
	T BMWEpics<T>::Validate(T const& data) { return data; }


	template<typename T>
	BMWEpics<T>::~BMWEpics()
	{
		if(channel_) channel_->StopMonitoring(this);
		channel_ = nullptr;
	}

	template<typename T>
	BMWEpics<T>::BMWEpics(BMWEpics const& other) noexcept
	: channel_(other.channel_)
	{
		if(channel_) channel_->StartMonitoring(this);	
	}
	template<typename T>
	BMWEpics<T>& BMWEpics<T>::operator=(BMWEpics const& other) noexcept
	{
		if(this == &other) return *this;
		if(channel_) channel_->StopMonitoring(this);

		channel_ = other.channel_;
		if(channel_) channel_->StartMonitoring(this);
	}

	template<typename T>
	EpicChannel* BMWEpics<T>::GetChannel() const { return channel_; }

	template<typename T>
	void BMWEpics<T>::AttachChannel(const char* pv)
	{
		if(channel_) channel_->StopMonitoring(this);
		channel_ = EpicHandler::Instance().ConnectChannel(pv);
		channel_->StartMonitoring(this);
	}

};
