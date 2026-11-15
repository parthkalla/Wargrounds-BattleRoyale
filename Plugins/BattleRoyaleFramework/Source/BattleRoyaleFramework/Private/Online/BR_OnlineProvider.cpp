#include "Online/BR_OnlineProvider.h"

#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "OnlineSubsystem.h"

IOnlineSubsystem* FBROnlineProvider::Get(FName ProviderName)
{
	IOnlineSubsystem* Subsystem = IOnlineSubsystem::Get(ProviderName);
	return Subsystem && Subsystem->GetSubsystemName() != TEXT("NULL") ? Subsystem : nullptr;
}

FName FBROnlineProvider::GetActiveName()
{
	FString Override;
	if (FParse::Value(FCommandLine::Get(), TEXT("brprovider="), Override) && !Override.IsEmpty())
	{
		if (Override.Equals(TEXT("steam"), ESearchCase::IgnoreCase))
		{
			return FName(TEXT("STEAM"));
		}
		if (Override.Equals(TEXT("eos"), ESearchCase::IgnoreCase) || Override.Equals(TEXT("eok"), ESearchCase::IgnoreCase))
		{
			return FName(TEXT("EOK"));
		}
		return FName(*Override);
	}

	IOnlineSubsystem* DefaultSubsystem = IOnlineSubsystem::Get();
	return DefaultSubsystem ? DefaultSubsystem->GetSubsystemName() : NAME_None;
}

IOnlineSubsystem* FBROnlineProvider::GetActive()
{
	const FName ActiveName = GetActiveName();
	return ActiveName.IsNone() ? nullptr : Get(ActiveName);
}
