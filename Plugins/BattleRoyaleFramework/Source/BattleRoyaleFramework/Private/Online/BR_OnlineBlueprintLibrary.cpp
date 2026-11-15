#include "Online/BR_OnlineBlueprintLibrary.h"
#include "Online/BR_OnlineProvider.h"

#include "Interfaces/OnlineIdentityInterface.h"
#include "OnlineSubsystem.h"

namespace BROnline
{
	static IOnlineSubsystem* Active()
	{
		return FBROnlineProvider::GetActive();
	}

	static IOnlineSubsystem* Find(FName Name)
	{
		return FBROnlineProvider::Get(Name);
	}
}

EBR_OnlineProvider UBR_OnlineBlueprintLibrary::GetActiveProvider()
{
	const IOnlineSubsystem* Subsystem = BROnline::Active();
	if (!Subsystem)
	{
		return EBR_OnlineProvider::None;
	}

	const FString Name = Subsystem->GetSubsystemName().ToString();
	if (Name.Equals(TEXT("EOK"), ESearchCase::IgnoreCase) || Name.Equals(TEXT("EOS"), ESearchCase::IgnoreCase) || Name.Equals(TEXT("EOSPlus"), ESearchCase::IgnoreCase))
	{
		return EBR_OnlineProvider::EOS;
	}
	if (Name.Equals(TEXT("STEAM"), ESearchCase::IgnoreCase))
	{
		return EBR_OnlineProvider::Steam;
	}
	if (Name.Equals(TEXT("NULL"), ESearchCase::IgnoreCase))
	{
		return EBR_OnlineProvider::None;
	}
	return EBR_OnlineProvider::Other;
}

FString UBR_OnlineBlueprintLibrary::GetActiveSubsystemName()
{
	const IOnlineSubsystem* Subsystem = BROnline::Active();
	return Subsystem ? Subsystem->GetSubsystemName().ToString() : FString(TEXT("None"));
}

bool UBR_OnlineBlueprintLibrary::IsOnlineSubsystemAvailable(FName SubsystemName)
{
	const IOnlineSubsystem* Subsystem = BROnline::Find(SubsystemName);
	return Subsystem && Subsystem->GetSubsystemName() != TEXT("NULL");
}

bool UBR_OnlineBlueprintLibrary::IsEOSAvailable()
{
	return IsOnlineSubsystemAvailable(FName(TEXT("EOK"))) || IsOnlineSubsystemAvailable(FName(TEXT("EOS")));
}

bool UBR_OnlineBlueprintLibrary::IsSteamAvailable()
{
	return IsOnlineSubsystemAvailable(FName(TEXT("STEAM")));
}

bool UBR_OnlineBlueprintLibrary::IsLocalUserLoggedIn(int32 LocalUserNum)
{
	const IOnlineSubsystem* Subsystem = BROnline::Active();
	const IOnlineIdentityPtr Identity = Subsystem ? Subsystem->GetIdentityInterface() : nullptr;
	return Identity.IsValid() && Identity->GetLoginStatus(LocalUserNum) == ELoginStatus::LoggedIn;
}

FString UBR_OnlineBlueprintLibrary::GetLocalUserId(int32 LocalUserNum)
{
	const IOnlineSubsystem* Subsystem = BROnline::Active();
	const IOnlineIdentityPtr Identity = Subsystem ? Subsystem->GetIdentityInterface() : nullptr;
	if (!Identity.IsValid())
	{
		return FString();
	}

	const TSharedPtr<const FUniqueNetId> UserId = Identity->GetUniquePlayerId(LocalUserNum);
	return UserId.IsValid() ? UserId->ToString() : FString();
}
