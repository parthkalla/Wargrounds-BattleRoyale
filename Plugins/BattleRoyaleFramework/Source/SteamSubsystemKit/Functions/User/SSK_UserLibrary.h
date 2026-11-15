// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Runtime/Launch/Resources/Version.h"
#include "SSK_SharedFile.h"
#include "SSK_SoundWaveProcedural.h"
#include "SteamSubsystemKit/Functions/GameServer/SSK_GameServerLibrary.h"

#include "SSK_UserLibrary.generated.h"

/**
 * 
 */
UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_UserLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, DisplayName = "Advertise Game", meta=(Keywords="AdvertiseGame"), Category="Steam Subsystem Kit || SDK Functions || User")
	static void AdvertiseGame(FSSK_SteamId GameServerId, FString GameServerIP, int32 GameServerPort);

	UFUNCTION(BlueprintCallable, DisplayName = "Begin Auth Session", meta=(Keywords="BeginAuthSession"), Category="Steam Subsystem Kit || SDK Functions || User")
	static TEnumAsByte<ESSK_BeginAuthSessionResult> BeginAuthSession(TArray<uint8> Ticket, FSSK_SteamId EntitySteamId);
	
	UFUNCTION(BlueprintCallable, DisplayName = "Is Behind NAT", meta=(Keywords="BIsBehindNAT"), Category="Steam Subsystem Kit || SDK Functions || User")
	static bool IsBehindNAT();

	UFUNCTION(BlueprintCallable, DisplayName = "Is Phone Identifying", meta=(Keywords="BIsPhoneIdentifying"), Category="Steam Subsystem Kit || SDK Functions || User")
	static bool IsPhoneIdentifying();

	UFUNCTION(BlueprintCallable, DisplayName = "Is Phone Requiring Verification", meta=(Keywords="BIsPhoneRequiringVerification"), Category="Steam Subsystem Kit || SDK Functions || User")
	static bool IsPhoneRequiringVerification();

	UFUNCTION(BlueprintCallable, DisplayName = "Is Phone Verified", meta=(Keywords="BIsPhoneVerified"), Category="Steam Subsystem Kit || SDK Functions || User")
	static bool IsPhoneVerified();

	UFUNCTION(BlueprintCallable, DisplayName = "Is Two Factor Enabled", meta=(Keywords="BIsTwoFactorEnabled"), Category="Steam Subsystem Kit || SDK Functions || User")
	static bool IsTwoFactorEnabled();

	UFUNCTION(BlueprintCallable, DisplayName = "Logged On", meta=(Keywords="BLoggedOn"), Category="Steam Subsystem Kit || SDK Functions || User")
	static bool LoggedOn();

	UFUNCTION(BlueprintPure, DisplayName = "Logged On as Pure", meta=(Keywords="BLoggedOn"), Category="Steam Subsystem Kit || SDK Functions || User")
	static bool LoggedOnPure();

	UFUNCTION(BlueprintCallable, DisplayName = "Cancel Auth Ticket", meta=(Keywords="CancelAuthTicket"), Category="Steam Subsystem Kit || SDK Functions || User")
	static void CancelAuthTicket(int32 AuthTicket);

	UFUNCTION(BlueprintCallable, DisplayName = "Decompress Voice", meta=(Keywords="DecompressVoice"), Category="Steam Subsystem Kit || SDK Functions || User")
	static TEnumAsByte<ESSK_VoiceResult> DecompressVoice(const TArray<uint8>& Compressed, int32 DesiredSampleRate, TArray<uint8>& Uncompressed, int32& BytesWritten);

	UFUNCTION(BlueprintCallable, DisplayName = "End Auth Session", meta=(Keywords="EndAuthSession"), Category="Steam Subsystem Kit || SDK Functions || User")
	static void EndAuthSession(FSSK_SteamId SteamId);

	UFUNCTION(BlueprintCallable, DisplayName = "Get Auth Session Ticket", meta=(Keywords="GetAuthSessionTicket"), Category="Steam Subsystem Kit || SDK Functions || User")
	static int32 GetAuthSessionTicket(TArray<uint8>& Ticket, FSSK_SteamNetworkingIdentity Identity);

	UFUNCTION(BlueprintCallable, DisplayName = "Get Auth Ticket For Web Api", meta=(Keywords="GetAuthTicketForWebApi"), Category="Steam Subsystem Kit || SDK Functions || User")
	static int32 GetAuthTicketForWebApi(FString Identity);

	UFUNCTION(BlueprintCallable, DisplayName = "Get Available Voice", meta=(Keywords="GetAvailableVoice"), Category="Steam Subsystem Kit || SDK Functions || User")
	static TEnumAsByte<ESSK_VoiceResult> GetAvailableVoice(int32& Compressed, int32& Uncompressed, int32 DesiredSampleRate);

	UFUNCTION(BlueprintCallable, DisplayName = "Get Encrypted App Ticket", meta=(Keywords="GetEncryptedAppTicket"), Category="Steam Subsystem Kit || SDK Functions || User")
	static bool GetEncryptedAppTicket(TArray<uint8>& Ticket);

	UFUNCTION(BlueprintCallable, DisplayName = "Get Game Badge Level", meta=(Keywords="GetGameBadgeLevel"), Category="Steam Subsystem Kit || SDK Functions || User")
	static int32 GetGameBadgeLevel(int32 Series, bool Foil);

	UFUNCTION(BlueprintCallable, DisplayName = "Get Player Steam Level", meta=(Keywords="GetPlayerSteamLevel"), Category="Steam Subsystem Kit || SDK Functions || User")
	static int32 GetPlayerSteamLevel();

	UFUNCTION(BlueprintCallable, DisplayName = "Get Steam Id", meta=(Keywords="GetSteamId"), Category="Steam Subsystem Kit || SDK Functions || User")
	static FSSK_SteamId GetSteamId();

	UFUNCTION(BlueprintPure, DisplayName = "Get Steam Id as Pure", meta=(Keywords="GetSteamId"), Category="Steam Subsystem Kit || SDK Functions || User")
	static FSSK_SteamId GetSteamIdPure();
	
	UFUNCTION(BlueprintCallable, DisplayName = "Get Voice", meta=(Keywords="GetVoice"), Category="Steam Subsystem Kit || SDK Functions || User")
	static TEnumAsByte<ESSK_VoiceResult> GetVoice(bool bWantCompressed, TArray<uint8>& DestBuffer, int32& BytesWritten);

	UFUNCTION(BlueprintCallable, DisplayName = "Get Voice Optimal Sample Rate", meta=(Keywords="GetVoiceOptimalSampleRate"), Category="Steam Subsystem Kit || SDK Functions || User")
	static int32 GetVoiceOptimalSampleRate();

	UFUNCTION(BlueprintCallable, DisplayName = "Start Voice Recording", meta=(Keywords="StartVoiceRecording"), Category="Steam Subsystem Kit || SDK Functions || User")
	static void StartVoiceRecording();

	UFUNCTION(BlueprintCallable, DisplayName = "Stop Voice Recording", meta=(Keywords="StopVoiceRecording"), Category="Steam Subsystem Kit || SDK Functions || User")
	static void StopVoiceRecording();

	UFUNCTION(BlueprintCallable, DisplayName = "Remove All Remote Talkers", meta=(Keywords="RemoveAllRemoteTalkers", ToolTip="Removes all remote VOIP talkers. Useful when changing maps to clean up VOIP references."), Category="Steam Subsystem Kit || SDK Functions || User")
	static void RemoveAllRemoteTalkers();

	UFUNCTION(BlueprintCallable, DisplayName = "Restart VOIP After Map Change", meta=(Keywords="RestartVOIP", ToolTip="Restarts VOIP recording after map change. Call this after RemoveAllRemoteTalkers when the new map is loaded."), Category="Steam Subsystem Kit || SDK Functions || User")
	static void RestartVOIPAfterMapChange();

	UFUNCTION(BlueprintCallable, DisplayName = "Get All Connected Players", meta=(Keywords="GetAllConnectedPlayers", ToolTip="Gets all connected players for VOIP cleanup. Use this to iterate through PlayerStates and clean up VOIPTalker references before map change."), Category="Steam Subsystem Kit || SDK Functions || User")
	static TArray<FSSK_SteamId> GetAllConnectedPlayers();

	UFUNCTION(BlueprintCallable, DisplayName = "User Has License For App", meta=(Keywords="UserHasLicenseForApp"), Category="Steam Subsystem Kit || SDK Functions || User")
	static bool UserHasLicenseForApp(FSSK_SteamId SteamId, int32 AppId);

	UFUNCTION(BlueprintCallable, DisplayName = "Construct SIK Sound Wave Procedural", meta=(Keywords="ConstructSIKSoundWaveProcedural"), Category="Steam Subsystem Kit || SDK Functions || User")
	static USSK_SoundWaveProcedural* ConstructSIKSoundWaveProcedural(int32 SampleRate, int32 NumChannels = 1, float Duration = 10000.0f);

	UFUNCTION(BlueprintCallable, DisplayName = "Destroy SIK Sound Wave Procedural", meta=(Keywords="DestroySIKSoundWaveProcedural"), Category="Steam Subsystem Kit || SDK Functions || User")
	static void DestroySIKSoundWaveProcedural(USSK_SoundWaveProcedural* SoundWaveProcedural);

	/*
	 * Gets the Steam player nickname (persona name) of the current logged-in user.
	 * Automatically fetches the nickname without requiring any inputs.
	 * @return - The Steam player nickname as a string. Returns empty string if Steam is not initialized or user is not logged in.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, DisplayName = "Get Steam Player Nickname", meta=(Keywords="GetSteamPlayerNickname GetNickname GetPlayerName"), Category="Steam Subsystem Kit || SDK Functions || User")
	static FString GetSteamPlayerNickname();
};
