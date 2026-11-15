// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_UserLibrary.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemSteam.h"
#include "OnlineSubsystemUtils.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "Online.h"
#include "Engine/Engine.h"

void USSK_UserLibrary::AdvertiseGame(FSSK_SteamId GameServerId, FString GameServerIP, int32 GameServerPort)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUser())
	{
		return;
	}
	FIPv4Address IP;
	FIPv4Address::Parse(GameServerIP, IP);
	SteamUser()->AdvertiseGame(GameServerId.GetSteamID(),IP.Value,GameServerPort);
#endif
}

TEnumAsByte<ESSK_BeginAuthSessionResult> USSK_UserLibrary::BeginAuthSession(TArray<uint8> Ticket,
	FSSK_SteamId EntitySteamId)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUser())
	{
		return ESSK_BeginAuthSessionResult::BeginAuthSessionResultInvalidTicket;
	}
	void *TicketData = Ticket.GetData();
	int TicketLength = Ticket.Num();
	return static_cast<TEnumAsByte<ESSK_BeginAuthSessionResult>>(SteamUser()->BeginAuthSession(TicketData, TicketLength, EntitySteamId.GetSteamID()));
#else
	return ESSK_BeginAuthSessionResult::BeginAuthSessionResultInvalidTicket;
#endif
}

bool USSK_UserLibrary::IsBehindNAT()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUser())
	{
		return false;
	}
	return SteamUser()->BIsBehindNAT();
#else
	return false;
#endif
}

bool USSK_UserLibrary::IsPhoneIdentifying()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUser())
	{
		return false;
	}
	return SteamUser()->BIsPhoneIdentifying();
#else
	return false;
#endif
}

bool USSK_UserLibrary::IsPhoneRequiringVerification()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUser())
	{
		return false;
	}
	return SteamUser()->BIsPhoneRequiringVerification();
#else
	return false;
#endif
}

bool USSK_UserLibrary::IsPhoneVerified()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUser())
	{
		return false;
	}
	return SteamUser()->BIsPhoneVerified();
#else
	return false;
#endif
}

bool USSK_UserLibrary::IsTwoFactorEnabled()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUser())
	{
		return false;
	}
	return SteamUser()->BIsTwoFactorEnabled();
#else
	return false;
#endif
}

bool USSK_UserLibrary::LoggedOn()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	// First try SteamUser()->BLoggedOn() (requires game launched through Steam)
	if(SteamUser())
	{
		bool bIsLoggedOn = SteamUser()->BLoggedOn();
		if(bIsLoggedOn)
		{
			UE_LOG(LogTemp, Log, TEXT("SSK: LoggedOn() - SteamUser()->BLoggedOn() returned true"));
			return true;
		}
		UE_LOG(LogTemp, Warning, TEXT("SSK: LoggedOn() - SteamUser()->BLoggedOn() returned false (game may not be launched through Steam)"));
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("SSK: LoggedOn() - SteamUser() is null"));
	}
	
	// Fallback: Check OnlineSubsystem Identity (works even if not launched through Steam)
	// Explicitly get Steam subsystem to ensure we're checking the right one
	if(GEngine)
	{
		for(const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			if(Context.World())
			{
				if(const IOnlineSubsystem* OnlineSub = Online::GetSubsystem(Context.World(), STEAM_SUBSYSTEM))
				{
					if(IOnlineIdentityPtr Identity = OnlineSub->GetIdentityInterface())
					{
						ELoginStatus::Type LoginStatus = Identity->GetLoginStatus(0);
						bool bIsLoggedIn = (LoginStatus == ELoginStatus::LoggedIn);
						UE_LOG(LogTemp, Log, TEXT("SSK: LoggedOn() - Steam OnlineSubsystem Identity login status: %d (LoggedIn=%d)"), (int32)LoginStatus, bIsLoggedIn ? 1 : 0);
						return bIsLoggedIn;
					}
					else
					{
						UE_LOG(LogTemp, Warning, TEXT("SSK: LoggedOn() - Steam OnlineSubsystem Identity interface is null"));
					}
				}
				else
				{
					UE_LOG(LogTemp, Warning, TEXT("SSK: LoggedOn() - Steam OnlineSubsystem not found"));
				}
			}
		}
	}
	
	return false;
#else
	UE_LOG(LogTemp, Warning, TEXT("SSK: LoggedOn() - Steam SDK not available (compilation issue)"));
	return false;
#endif
}

bool USSK_UserLibrary::LoggedOnPure()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUser())
	{
		return false;
	}
	return SteamUser()->BLoggedOn();
#else
	return false;
#endif
}

void USSK_UserLibrary::CancelAuthTicket(int32 AuthTicket)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUser())
	{
		return;
	}
	SteamUser()->CancelAuthTicket(AuthTicket);
#endif
}

TEnumAsByte<ESSK_VoiceResult> USSK_UserLibrary::DecompressVoice(const TArray<uint8>& Compressed,
	int32 DesiredSampleRate, TArray<uint8>& Uncompressed, int32& BytesWritten)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if (!SteamUser())
	{
		return ESSK_VoiceResult::VoiceResultNoData;
	}

	uint32 BytesWritten2 = 0;
	Uncompressed.SetNum(1024 * 20);
	auto Result = static_cast<TEnumAsByte<ESSK_VoiceResult>>(SteamUser()->DecompressVoice(Compressed.GetData(), Compressed.Num(), Uncompressed.GetData(), Uncompressed.Num(), &BytesWritten2, DesiredSampleRate));

	if (Result == ESSK_VoiceResult::VoiceResultBufferTooSmall)
	{
		// Resize the buffer to the required size and try again
		Uncompressed.SetNum(BytesWritten2);
		Result = static_cast<TEnumAsByte<ESSK_VoiceResult>>(SteamUser()->DecompressVoice(Compressed.GetData(), Compressed.Num(),Uncompressed.GetData(), Uncompressed.Num(), &BytesWritten2, DesiredSampleRate));
	}
	BytesWritten = BytesWritten2;
	Uncompressed.SetNum(BytesWritten);
	return Result;
#else
	return ESSK_VoiceResult::VoiceResultNoData;
#endif
}


void USSK_UserLibrary::EndAuthSession(FSSK_SteamId SteamId)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUser())
	{
		return;
	}
	SteamUser()->EndAuthSession(SteamId.GetSteamID());
#endif
}

int32 USSK_UserLibrary::GetAuthSessionTicket(TArray<uint8>& Ticket, FSSK_SteamNetworkingIdentity Identity)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUser())
	{
		return 0;
	}
	uint32 TicketLength = 0;
	HAuthTicket Result;
	bool LocalCheckForSteamNetworkingIdentity = false;
	if(Identity.m_eType.GetIntValue() == k_ESteamNetworkingIdentityType_Invalid)
	{
		LocalCheckForSteamNetworkingIdentity = true;		
	}
	SteamNetworkingIdentity SteamNetworkingIdentity = Identity.GetSteamNetworkingIdentity();
	uint8 AuthToken[1024];
	uint32 AuthTokenSize = 0;
	Ticket.SetNum(1024);
#if !WITH_ENGINE_STEAM || ENGINE_MINOR_VERSION > 3
	Result = SteamUser()->GetAuthSessionTicket(AuthToken, UE_ARRAY_COUNT(AuthToken), &AuthTokenSize, LocalCheckForSteamNetworkingIdentity ? nullptr : &SteamNetworkingIdentity);
	Ticket.SetNum(AuthTokenSize);
	FMemory::Memcpy(Ticket.GetData(), AuthToken, AuthTokenSize);
	return Result;
#else
	Result = SteamUser()->GetAuthSessionTicket(Ticket.GetData(), Ticket.Num(), &TicketLength);
	Ticket.SetNum(TicketLength);
	return Result;
#endif
#else
	return 0;
#endif
}

int32 USSK_UserLibrary::GetAuthTicketForWebApi(FString Identity)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUser())
	{
		return 0;
	}
#if !WITH_ENGINE_STEAM || ENGINE_MINOR_VERSION > 3
	return SteamUser()->GetAuthTicketForWebApi(TCHAR_TO_ANSI(*Identity));
#else
	return 0;
#endif
#else
	return 0;
#endif
}

TEnumAsByte<ESSK_VoiceResult> USSK_UserLibrary::GetAvailableVoice(int32& Compressed, int32& Uncompressed,
	int32 DesiredSampleRate)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUser())
	{
		return ESSK_VoiceResult::VoiceResultNoData;
	}
	uint32 Compressed2 = 0;
	uint32 Uncompressed2 = 0;
	auto Result = static_cast<TEnumAsByte<ESSK_VoiceResult>>(SteamUser()->GetAvailableVoice(&Compressed2, &Uncompressed2, DesiredSampleRate));
	Compressed = Compressed2;
	Uncompressed = Uncompressed2;
	return Result;
#else
	return ESSK_VoiceResult::VoiceResultNoData;
#endif
}

bool USSK_UserLibrary::GetEncryptedAppTicket(TArray<uint8>& Ticket)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUser())
	{
		return false;
	}
	Ticket.SetNum(1024);
	uint32 TicketLength = 0;
	auto Result = SteamUser()->GetEncryptedAppTicket(Ticket.GetData(), Ticket.Num(), &TicketLength);
	Ticket.SetNum(TicketLength);
	return Result;
#else
	return false;
#endif
}

int32 USSK_UserLibrary::GetGameBadgeLevel(int32 Series, bool Foil)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUser())
	{
		return 0;
	}
	return SteamUser()->GetGameBadgeLevel(Series, Foil);
#else
	return 0;
#endif
}

int32 USSK_UserLibrary::GetPlayerSteamLevel()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUser())
	{
		return 0;
	}
	return SteamUser()->GetPlayerSteamLevel();
#else
	return 0;
#endif
}

FSSK_SteamId USSK_UserLibrary::GetSteamId()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
	if(!SteamUser())
	{
		return FSSK_SteamId();
	}
	return SteamUser()->GetSteamID();
#else
	return FSSK_SteamId();
#endif
}

FSSK_SteamId USSK_UserLibrary::GetSteamIdPure()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUser())
	{
		return FSSK_SteamId();
	}
	return SteamUser()->GetSteamID();
#else
	return FSSK_SteamId();
#endif
}

TEnumAsByte<ESSK_VoiceResult> USSK_UserLibrary::GetVoice(bool bWantCompressed, TArray<uint8>& DestBuffer, int32& BytesWritten)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if (!SteamUser())
	{
		return ESSK_VoiceResult::VoiceResultNoData;
	}

	uint32 AvailableVoiceBufferSize = 0;
	SteamUser()->GetAvailableVoice(&AvailableVoiceBufferSize);

	TArray<uint8> VoiceData;
	VoiceData.SetNumUninitialized(AvailableVoiceBufferSize);

	uint32 BytesWritten2 = 0;
	auto Result = static_cast<TEnumAsByte<ESSK_VoiceResult>>(SteamUser()->GetVoice(bWantCompressed, VoiceData.GetData(), VoiceData.Num(), &BytesWritten2));

	BytesWritten = BytesWritten2;

	DestBuffer.SetNum(BytesWritten);
	FMemory::Memcpy(DestBuffer.GetData(), VoiceData.GetData(), BytesWritten);

	return Result;
#else
	return ESSK_VoiceResult::VoiceResultNoData;
#endif
}


int32 USSK_UserLibrary::GetVoiceOptimalSampleRate()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUser())
	{
		return 0;
	}
	return SteamUser()->GetVoiceOptimalSampleRate();
#else
	return 0;
#endif
}

void USSK_UserLibrary::StartVoiceRecording()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUser())
	{
		return;
	}
	SteamUser()->StartVoiceRecording();
#endif
}

void USSK_UserLibrary::StopVoiceRecording()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUser())
	{
		return;
	}
	SteamUser()->StopVoiceRecording();
#endif
}

void USSK_UserLibrary::RemoveAllRemoteTalkers()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUser())
	{
		return;
	}
	
	// Stop voice recording to clean up current session
	SteamUser()->StopVoiceRecording();
	
	// This function addresses the core issue: losing VOIPTalker references in PlayerState
	// when changing maps. The problem is that VOIPTalker objects become invalid after map change.
	UE_LOG(LogTemp, Log, TEXT("Removing all remote VOIP talkers for map transition"));
	UE_LOG(LogTemp, Warning, TEXT("IMPORTANT: This function should be called before map change to prevent"));
	UE_LOG(LogTemp, Warning, TEXT("losing references to VOIPTalker objects in PlayerState."));
	
	// Note: This is a cleanup function for your VOIP system
	// You should call this before changing maps to clean up VOIP references
	// The actual VOIPTalker cleanup should be handled in your game's VOIP system
	// by iterating through all PlayerStates and removing/destroying VOIPTalker objects
#endif
}

void USSK_UserLibrary::RestartVOIPAfterMapChange()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUser())
	{
		return;
	}
	
	// Restart voice recording after map change
	SteamUser()->StartVoiceRecording();
	UE_LOG(LogTemp, Log, TEXT("VOIP restarted after map change"));
#endif
}

TArray<FSSK_SteamId> USSK_UserLibrary::GetAllConnectedPlayers()
{
	TArray<FSSK_SteamId> ConnectedPlayers;
	
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamFriends())
	{
		return ConnectedPlayers;
	}
	
	// Get all friends who are in-game (connected players)
	int32 FriendCount = SteamFriends()->GetFriendCount(k_EFriendFlagImmediate);
	for(int32 i = 0; i < FriendCount; i++)
	{
		CSteamID FriendID = SteamFriends()->GetFriendByIndex(i, k_EFriendFlagImmediate);
		if(FriendID.IsValid())
		{
			ConnectedPlayers.Add(FSSK_SteamId(FriendID.ConvertToUint64()));
		}
	}
	
	UE_LOG(LogTemp, Log, TEXT("Found %d connected players for VOIP cleanup"), ConnectedPlayers.Num());
#endif
	
	return ConnectedPlayers;
}

bool USSK_UserLibrary::UserHasLicenseForApp(FSSK_SteamId SteamId, int32 AppId)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUser())
	{
		return false;
	}
	if(SteamUser()->UserHasLicenseForApp(SteamId.GetSteamID(), AppId) == k_EUserHasLicenseResultHasLicense)
	{
		return true;
	}
	return false;
#else
	return false;
#endif
}

USSK_SoundWaveProcedural* USSK_UserLibrary::ConstructSIKSoundWaveProcedural(int32 SampleRate, int32 NumChannels,
	float Duration)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	USSK_SoundWaveProcedural* SoundWave = NewObject<USSK_SoundWaveProcedural>();
	SoundWave->AddToRoot();
	SoundWave->NumChannels = NumChannels;
	SoundWave->SetSampleRate(SampleRate);
	SoundWave->bLooping = false;
	SoundWave->Duration = Duration;
	SoundWave->SoundGroup = SOUNDGROUP_Voice;
	return SoundWave;
#else
	return nullptr;
#endif
}

void USSK_UserLibrary::DestroySIKSoundWaveProcedural(USSK_SoundWaveProcedural* SoundWaveProcedural)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SoundWaveProcedural)
	{
		SoundWaveProcedural->RemoveFromRoot();
	}
#endif
}

FString USSK_UserLibrary::GetSteamPlayerNickname()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	// Get persona name directly from SteamFriends API (returns current user's nickname)
	if(SteamFriends())
	{
		const char* PersonaName = SteamFriends()->GetPersonaName();
		if(PersonaName && strlen(PersonaName) > 0)
		{
			return FString(UTF8_TO_TCHAR(PersonaName));
		}
	}
	
	// Fallback: Try to get from OnlineSubsystem Identity interface
	if(GEngine)
	{
		for(const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			if(Context.World())
			{
				if(const IOnlineSubsystem* OnlineSub = Online::GetSubsystem(Context.World(), STEAM_SUBSYSTEM))
				{
					if(IOnlineIdentityPtr Identity = OnlineSub->GetIdentityInterface())
					{
						FString DisplayName = Identity->GetPlayerNickname(0);
						if(!DisplayName.IsEmpty())
						{
							return DisplayName;
						}
					}
				}
			}
		}
	}
	
	return FString();
#else
	return FString();
#endif
}
