#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Shared/BR_Enums.h"
#include "BR_PartySubsystem.generated.h"

class FOnlineSessionSearchResult;
class FUniqueNetId;

UENUM(BlueprintType)
enum class EBR_OnlineLoginState : uint8
{
	Offline,
	LoggingIn,
	LoggedIn,
	Failed
};

UENUM(BlueprintType)
enum class EBR_LobbyPerspective : uint8
{
	TPP UMETA(DisplayName = "Third Person"),
	FPP UMETA(DisplayName = "First Person")
};

USTRUCT(BlueprintType)
struct FBR_LobbySettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle Royale|Lobby")
	EBR_TeamSize TeamSize = EBR_TeamSize::Squad;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle Royale|Lobby")
	FString MapId = TEXT("WargroundsIsland");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle Royale|Lobby")
	FString MapPath = TEXT("/Game/maps/Level_Battle");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle Royale|Lobby")
	EBR_LobbyPerspective Perspective = EBR_LobbyPerspective::TPP;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle Royale|Lobby")
	int32 MaxPartySize = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle Royale|Lobby")
	bool bCrossplay = true;
};

USTRUCT(BlueprintType)
struct FBR_Friend
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Battle Royale|Online")
	FString Name;
	UPROPERTY(BlueprintReadOnly, Category = "Battle Royale|Online")
	FString Id;
	UPROPERTY(BlueprintReadOnly, Category = "Battle Royale|Online")
	bool bOnline = false;
	UPROPERTY(BlueprintReadOnly, Category = "Battle Royale|Online")
	bool bInvited = false;
};

struct FBR_PendingInvite
{
	FString From;
	TSharedPtr<FOnlineSessionSearchResult> Result;
};

/**
 * Epic Online Services party: Epic Account login, friends list, lobby (EOS lobby session with presence) that friends
 * are invited to, joining an accepted invite and travelling together. The front-end lobby becomes a listen server
 * the first time someone is invited; the host's START then server-travels the whole party into the match.
 */
UCLASS()
class BATTLEROYALEFRAMEWORK_API UBR_PartySubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	// Compatibility alias for the native Slate lobby code; Blueprint uses EBR_OnlineLoginState.
	using ELogin = EBR_OnlineLoginState;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	static UBR_PartySubsystem* Get(const UObject* WorldContext);

	UFUNCTION(BlueprintCallable, Category = "Battle Royale|Online")
	void Login();
	UFUNCTION(BlueprintPure, Category = "Battle Royale|Online")
	EBR_OnlineLoginState GetLoginState() const { return LoginState; }
	UFUNCTION(BlueprintPure, Category = "Battle Royale|Online")
	FString GetDisplayName() const;
	UFUNCTION(BlueprintPure, Category = "Battle Royale|Online")
	FString GetStatusLine() const;
	UFUNCTION(BlueprintPure, Category = "Battle Royale|Online")
	FString GetActiveProviderName() const;
	UFUNCTION(BlueprintPure, Category = "Battle Royale|Online")
	bool IsCrossplayReady() const;

	UFUNCTION(BlueprintPure, Category = "Battle Royale|Lobby")
	FBR_LobbySettings GetLobbySettings() const { return LobbySettings; }
	UFUNCTION(BlueprintCallable, Category = "Battle Royale|Lobby")
	void SetTeamSize(EBR_TeamSize TeamSize);
	UFUNCTION(BlueprintCallable, Category = "Battle Royale|Lobby")
	void SetMap(const FString& MapId, const FString& MapPath);
	UFUNCTION(BlueprintCallable, Category = "Battle Royale|Lobby")
	void SetPerspective(EBR_LobbyPerspective Perspective);
	UFUNCTION(BlueprintCallable, Category = "Battle Royale|Lobby")
	void SetCrossplayEnabled(bool bEnabled);
	UFUNCTION(BlueprintPure, Category = "Battle Royale|Lobby")
	TArray<FString> GetSupportedMapIds() const;

	UFUNCTION(BlueprintPure, Category = "Battle Royale|Online")
	const TArray<FBR_Friend>& GetFriends() const { return Friends; }
	UFUNCTION(BlueprintCallable, Category = "Battle Royale|Online")
	void RefreshFriends();
	UFUNCTION(BlueprintCallable, Category = "Battle Royale|Online")
	void InviteFriend(const FString& FriendId);

	const TArray<FBR_PendingInvite>& GetInvites() const { return Invites; }
	UFUNCTION(BlueprintCallable, Category = "Battle Royale|Online")
	void AcceptInvite(int32 Index);
	UFUNCTION(BlueprintCallable, Category = "Battle Royale|Online")
	void DeclineInvite(int32 Index);

	/** Names of everyone in the lobby, local player first. */
	UFUNCTION(BlueprintPure, Category = "Battle Royale|Online")
	TArray<FString> GetPartyNames() const;
	UFUNCTION(BlueprintPure, Category = "Battle Royale|Online")
	bool IsPartyClient() const;
	UFUNCTION(BlueprintPure, Category = "Battle Royale|Online")
	bool HasSession() const { return bSessionReady; }

	/** Lobby toggles, saved between runs. Auto-fill off keeps random players / bots out of your team. */
	bool IsMicOn() const { return bMicOn; }
	bool IsSpeakerOn() const { return bSpeakerOn; }
	bool IsAutoFill() const { return bAutoFill; }
	UFUNCTION(BlueprintCallable, Category = "Battle Royale|Online|Voice")
	void SetMicOn(bool bOn);
	UFUNCTION(BlueprintCallable, Category = "Battle Royale|Online|Voice")
	void SetSpeakerOn(bool bOn);
	UFUNCTION(BlueprintCallable, Category = "Battle Royale|Online|Party")
	void SetAutoFill(bool bOn);
	/** Reapplies mic / speaker state to the online voice interface (new players, new level). */
	void ApplyVoice();
	static bool IsAutoFillEnabled(const UObject* WorldContext);

private:
	bool Tick(float DeltaTime);
	void EnsureSession();
	void BindDelegates();
	void OnLoginComplete(int32 LocalUserNum, bool bOk, const FUniqueNetId& UserId, const FString& Error);
	void OnFriendsRead(int32 LocalUserNum, bool bOk, const FString& ListName, const FString& Error);
	void OnCreateSession(FName SessionName, bool bOk);
	void OnInviteReceived(const FUniqueNetId& UserId, const FUniqueNetId& FromId, const FString& AppId, const FOnlineSessionSearchResult& Result);
	void OnInviteAccepted(bool bOk, int32 ControllerId, TSharedPtr<const FUniqueNetId> UserId, const FOnlineSessionSearchResult& Result);
	void JoinResult(const FOnlineSessionSearchResult& Result);
	void OnJoinSession(FName SessionName, int32 Result);
	void SendPendingInvites();
	void SaveSettings() const;

	EBR_OnlineLoginState LoginState = EBR_OnlineLoginState::Offline;
	FString LastError;
	TArray<FBR_Friend> Friends;
	TArray<FBR_PendingInvite> Invites;
	TArray<FString> QueuedInvites;
	TSharedPtr<FOnlineSessionSearchResult> PendingJoin;
	FTSTicker::FDelegateHandle TickHandle;
	float FriendsTimer = 0.f;
	bool bCreatingSession = false;
	bool bSessionReady = false;
	bool bJoining = false;
	bool bBound = false;
	bool bMicOn = true;
	bool bSpeakerOn = true;
	bool bAutoFill = true;
	FBR_LobbySettings LobbySettings;
	float VoiceTimer = 0.f;
	int32 VoicePlayers = -1;
};
