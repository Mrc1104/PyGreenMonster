#include "Amplitude.h"
#include "Waveforms.h"
using namespace BMW;

Amplitude::Amplitude(Coil* coil, Sender<BMWMsg> sender)
: ptr_(std::make_unique<SineAmplitude>(coil, sender)) {}
		
Amplitude::Amplitude(Amplitude const& other) : ptr_( other.ptr_ ? other.ptr_->Clone() : nullptr ) {}
Amplitude& Amplitude::operator=(Amplitude const& other)
{
	if( this != &other ) {
		ptr_ = other.ptr_ ? other.ptr_->Clone() : nullptr;
	}
	return *this;
}

void Amplitude::Set(dataType input) 
{
	ptr_->Set(input);
}
Amplitude::dataType Amplitude::Get() const
{
	return ptr_->Get();
}

std::unique_ptr<BaseAmplitude> Amplitude::Clone() const
{
	return ptr_->Clone();
}

void Amplitude::Attach(std::string_view pv)
{
	ptr_->Attach(pv);
}

bool Amplitude::Broadcast()
{
	return ptr_->Broadcast();
}
bool Amplitude::SetAndBroadcast(dataType input)
{
	ptr_->Set(input);
	return ptr_->Broadcast();
}

std::optional<Amplitude::dataType> Amplitude::GetRemote() const
{
	return ptr_->GetRemote();	
}
