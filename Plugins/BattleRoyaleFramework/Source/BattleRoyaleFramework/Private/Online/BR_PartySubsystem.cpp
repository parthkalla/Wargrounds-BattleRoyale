#include "Online/BR_PartySubsystem.h"
#include "Online/BR_OnlineProvider.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/IConsoleManager.h"
#include "Interfaces/OnlineFriendsInterface.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "Interfaces/OnlinePresenceInterface.h"
#include "Interfaces/VoiceInterface.h"
#include "Misc/ConfigCacheIni.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Online/OnlineSessionNames.h"
#include "OnlineSessionSettings.h"
#include "OnlineSubsystem.h"

DEFINE_LOG_CATEGORY_STATIC(LogBRParty, Log, All);

namespace BRParty
{
	const TCHAR* LobbyMap = TEXT("/Game/BR_Lobby/L_BR_Lobby");
	const FName Session = NAME_GameSession;
	const FString FriendsList = TEXT("default");
	const TCHAR* Section = TEXT("BR.Party");

	IOnlineSubsystem* OSS()
	{
		return FBROnlineProvider::GetActive();
	}
	IOnlineIdentityPtr Identity() { IOnlineSubsystem* S = OSS(); return S ? S->GetIdentityInterface() : nullptr; }
	IOnlineSessionPtr Sessions() { IOnlineSubsystem* S = OSS(); return S ? S->GetSessionInterface() : nullptr; }
	IOnlineFriendsPtr FriendsApi() { IOnlineSubsystem* S = OSS(); return S ? S->GetFriendsInterface() : nullptr; }
}

static FAutoConsoleCommandWithWorldAndArgs CmdBRPartyInvite(TEXT("BR.PartyInvite"), TEXT("EOS party: invite friend by list index (see BR.PartyFriends)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UBR_PartySubsystem* Party = UBR_PartySubsystem::Get(World);
		const int32 Index = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 0;
		if (Party && Party->GetFriends().IsValidIndex(Index))
		{
			Party->InviteFriend(Party->GetFriends()[Index].Id);
		}
	}));

static FAutoConsoleCommandWithWorld CmdBRPartyFriends(TEXT("BR.PartyFriends"), TEXT("EOS party: log login state and friends."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
	{
		if (UBR_PartySubsystem* Party = UBR_PartySubsystem::Get(World))
		{
			UE_LOG(LogBRParty, Display, TEXT("BR party: %s, %d friends"), *Party->GetStatusLine(), Party->GetFriends().Num());
			for (int32 i = 0; i < Party->GetFriends().Num(); ++i)
			{
				const FBR_Friend& F = Party->GetFriends()[i];
				UE_LOG(LogBRParty, Display, TEXT("  %d %s %s"), i, *F.Name, F.bOnline ? TEXT("online") : TEXT("offline"));
			}
		}
	}));

UBR_PartySubsystem* UBR_PartySubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UBR_PartySubsystem>() : nullptr;
}

void UBR_PartySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	GConfig->GetBool(BRParty::Section, TEXT("Mic"), bMicOn, GGameUserSettingsIni);
	GConfig->GetBool(BRParty::Section, TEXT("Speaker"), bSpeakerOn, GGameUserSettingsIni);
	GConfig->GetBool(BRParty::Section, TEXT("AutoFill"), bAutoFill, GGameUserSettingsIni);
	GConfig->GetString(BRParty::Section, TEXT("MapId"), LobbySettings.MapId, GGameUserSettingsIni);
	GConfig->GetString(BRParty::Section, TEXT("MapPath"), LobbySettings.MapPath, GGameUserSettingsIni);
	int32 SavedTeamSize = static_cast<int32>(LobbySettings.TeamSize);
	GConfig->GetInt(BRParty::Section, TEXT("TeamSize"), SavedTeamSize, GGameUserSettingsIni);
	if (SavedTeamSize >= 0 && SavedTeamSize < UE_ARRAY_COUNT(BR_TeamSizeOrder))
	{
		LobbySettings.TeamSize = BR_TeamSizeOrder[SavedTeamSize];
	}
	int32 SavedPerspective = static_cast<int32>(LobbySettings.Perspective);
	GConfig->GetInt(BRParty::Section, TEXT("Perspective"), SavedPerspective, GGameUserSettingsIni);
	LobbySettings.Perspective = SavedPerspective == static_cast<int32>(EBR_LobbyPerspective::FPP) ? EBR_LobbyPerspective::FPP : EBR_LobbyPerspective::TPP;
	GConfig->GetBool(BRParty::Section, TEXT("Crossplay"), LobbySettings.bCrossplay, GGameUserSettingsIni);
	TickHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UBR_PartySubsystem::Tick), 0.25f);
}

void UBR_PartySubsystem::Deinitialize()
{
	FTSTicker::GetCoreTicker().RemoveTicker(TickHandle);
	if (IOnlineSessionPtr S = BRParty::Sessions())
	{
		S->ClearOnSessionInviteReceivedDelegates(this);
		S->ClearOnSessionUserInviteAcceptedDelegates(this);
		S->ClearOnCreateSessionCompleteDelegates(this);
		S->ClearOnJoinSessionCompleteDelegates(this);
	}
	if (IOnlineIdentityPtr Id = BRParty::Identity())
	{
		Id->ClearOnLoginCompleteDelegates(0, this);
	}
	if (IOnlineFriendsPtr F = BRParty::FriendsApi())
	{
		F->ClearOnFriendsChangeDelegates(0, this);
	}
	Super::Deinitialize();
}

void UBR_PartySubsystem::BindDelegates()
{
	if (bBound)
	{
		return;
	}
	IOnlineSessionPtr S = BRParty::Sessions();
	IOnlineIdentityPtr Id = BRParty::Identity();
	if (!S || !Id)
	{
		return;
	}
	bBound = true;
	Id->AddOnLoginCompleteDelegate_Handle(0, FOnLoginCompleteDelegate::CreateUObject(this, &UBR_PartySubsystem::OnLoginComplete));
	S->AddOnSessionInviteReceivedDelegate_Handle(FOnSessionInviteReceivedDelegate::CreateUObject(this, &UBR_PartySubsystem::OnInviteReceived));
	S->AddOnSessionUserInviteAcceptedDelegate_Handle(FOnSessionUserInviteAcceptedDelegate::CreateUObject(this, &UBR_PartySubsystem::OnInviteAccepted));
	S->AddOnCreateSessionCompleteDelegate_Handle(FOnCreateSessionCompleteDelegate::CreateUObject(this, &UBR_PartySubsystem::OnCreateSession));
	S->AddOnJoinSessionCompleteDelegate_Handle(FOnJoinSessionCompleteDelegate::CreateWeakLambda(this, [this](FName Name, EOnJoinSessionCompleteResult::Type Result)
	{
		OnJoinSession(Name, static_cast<int32>(Result));
	}));
}

bool UBR_PartySubsystem::Tick(float DeltaTime)
{
	if (LoginState == EBR_OnlineLoginState::Offline && !FParse::Param(FCommandLine::Get(), TEXT("BRNoEOS")) && !IsRunningDedicatedServer())
	{
		Login();
	}
	if (LoginState != EBR_OnlineLoginState::LoggedIn)
	{
		return true;
	}
	FriendsTimer -= DeltaTime;
	if (FriendsTimer <= 0.f)
	{
		FriendsTimer = 20.f;
		RefreshFriends();
	}
	EnsureSession();
	VoiceTimer -= DeltaTime;
	const UWorld* World = GetGameInstance()->GetWorld();
	const AGameStateBase* GS = World ? World->GetGameState() : nullptr;
	const int32 Players = GS ? GS->PlayerArray.Num() : 0;
	if (VoiceTimer <= 0.f || Players != VoicePlayers)
	{
		VoiceTimer = 5.f;
		VoicePlayers = Players;
		ApplyVoice();
	}
	return true;
}

void UBR_PartySubsystem::SaveSettings() const
{
	GConfig->SetBool(BRParty::Section, TEXT("Mic"), bMicOn, GGameUserSettingsIni);
	GConfig->SetBool(BRParty::Section, TEXT("Speaker"), bSpeakerOn, GGameUserSettingsIni);
	GConfig->SetBool(BRParty::Section, TEXT("AutoFill"), bAutoFill, GGameUserSettingsIni);
	GConfig->SetString(BRParty::Section, TEXT("MapId"), *LobbySettings.MapId, GGameUserSettingsIni);
	GConfig->SetString(BRParty::Section, TEXT("MapPath"), *LobbySettings.MapPath, GGameUserSettingsIni);
	GConfig->SetInt(BRParty::Section, TEXT("TeamSize"), static_cast<int32>(LobbySettings.TeamSize), GGameUserSettingsIni);
	GConfig->SetInt(BRParty::Section, TEXT("Perspective"), static_cast<int32>(LobbySettings.Perspective), GGameUserSettingsIni);
	GConfig->SetBool(BRParty::Section, TEXT("Crossplay"), LobbySettings.bCrossplay, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

void UBR_PartySubsystem::SetTeamSize(EBR_TeamSize TeamSize)
{
	LobbySettings.TeamSize = TeamSize;
	SaveSettings();
}

void UBR_PartySubsystem::SetMap(const FString& MapId, const FString& MapPath)
{
	if (!MapId.IsEmpty())
	{
		LobbySettings.MapId = MapId;
	}
	if (!MapPath.IsEmpty())
	{
		LobbySettings.MapPath = MapPath;
	}
	SaveSettings();
}

void UBR_PartySubsystem::SetPerspective(EBR_LobbyPerspective Perspective)
{
	LobbySettings.Perspective = Perspective;
	SaveSettings();
}

void UBR_PartySubsystem::SetCrossplayEnabled(bool bEnabled)
{
	LobbySettings.bCrossplay = bEnabled;
	SaveSettings();
}

TArray<FString> UBR_PartySubsystem::GetSupportedMapIds() const
{
	return { TEXT("WargroundsIsland"), TEXT("Dune"), TEXT("Frostpeak"), TEXT("NightOps") };
}

void UBR_PartySubsystem::SetMicOn(bool bOn)
{
	bMicOn = bOn;
	SaveSettings();
	ApplyVoice();
}

void UBR_PartySubsystem::SetSpeakerOn(bool bOn)
{
	bSpeakerOn = bOn;
	SaveSettings();
	ApplyVoice();
}

void UBR_PartySubsystem::SetAutoFill(bool bOn)
{
	bAutoFill = bOn;
	SaveSettings();
}

bool UBR_PartySubsystem::IsAutoFillEnabled(const UObject* WorldContext)
{
	const UBR_PartySubsystem* Party = Get(WorldContext);
	return !Party || Party->IsAutoFill();
}

void UBR_PartySubsystem::ApplyVoice()
{
	IOnlineSubsystem* Sub = BRParty::OSS();
	IOnlineVoicePtr Voice = Sub ? Sub->GetVoiceInterface() : nullptr;
	const UWorld* World = GetGameInstance()->GetWorld();
	if (!Voice || !World || World->GetNetMode() == NM_Standalone)
	{
		return;
	}
	if (bMicOn)
	{
		Voice->StartNetworkedVoice(0);
	}
	else
	{
		Voice->StopNetworkedVoice(0);
	}
	const APlayerController* PC = World->GetFirstPlayerController();
	if (const AGameStateBase* GS = World->GetGameState())
	{
		for (const APlayerState* PS : GS->PlayerArray)
		{
			if (!PS || (PC && PS == PC->PlayerState) || !PS->GetUniqueId().IsValid())
			{
				continue;
			}
			if (bSpeakerOn)
			{
				Voice->UnmuteRemoteTalker(0, *PS->GetUniqueId().GetUniqueNetId(), false);
			}
			else
			{
				Voice->MuteRemoteTalker(0, *PS->GetUniqueId().GetUniqueNetId(), false);
			}
		}
	}
}

void UBR_PartySubsystem::Login()
{
	BindDelegates();
	IOnlineIdentityPtr Id = BRParty::Identity();
	if (!Id)
	{
		LoginState = EBR_OnlineLoginState::Failed;
		LastError = TEXT("No online subsystem available");
		return;
	}
	if (Id->GetLoginStatus(0) == ELoginStatus::LoggedIn)
	{
		LoginState = EBR_OnlineLoginState::LoggedIn;
		return;
	}
	LoginState = EBR_OnlineLoginState::LoggingIn;
	UE_LOG(LogBRParty, Display, TEXT("BR party: %s login (credentials are read from the active online subsystem config)"), *GetActiveProviderName());
	Id->AutoLogin(0);
}

void UBR_PartySubsystem::OnLoginComplete(int32 LocalUserNum, bool bOk, const FUniqueNetId& UserId, const FString& Error)
{
	if (bOk)
	{
		LoginState = EBR_OnlineLoginState::LoggedIn;
		FriendsTimer = 0.f;
		UE_LOG(LogBRParty, Display, TEXT("BR party: logged in as %s"), *GetDisplayName());
		if (IOnlineFriendsPtr F = BRParty::FriendsApi())
		{
			F->AddOnFriendsChangeDelegate_Handle(0, FOnFriendsChangeDelegate::CreateWeakLambda(this, [this]() { FriendsTimer = 0.f; }));
		}
	}
	else if (LoginState != EBR_OnlineLoginState::LoggedIn)
	{
		LoginState = EBR_OnlineLoginState::Failed;
		LastError = Error;
		UE_LOG(LogBRParty, Warning, TEXT("BR party: Epic login failed: %s"), *Error);
	}
}

FString UBR_PartySubsystem::GetDisplayName() const
{
	IOnlineIdentityPtr Id = BRParty::Identity();
	const FString Nick = Id && LoginState == EBR_OnlineLoginState::LoggedIn ? Id->GetPlayerNickname(0) : FString();
	return (Nick.IsEmpty() ? FString(FPlatformProcess::UserName()) : Nick).ToUpper();
}

FString UBR_PartySubsystem::GetStatusLine() const
{
	switch (LoginState)
	{
	case EBR_OnlineLoginState::LoggedIn: return TEXT("ONLINE");
	case EBR_OnlineLoginState::LoggingIn: return TEXT("SIGNING IN...");
	case EBR_OnlineLoginState::Failed: return TEXT("OFFLINE");
	default: return TEXT("OFFLINE");
	}
}

FString UBR_PartySubsystem::GetActiveProviderName() const
{
	const FName Provider = FBROnlineProvider::GetActiveName();
	return Provider.IsNone() ? FString(TEXT("NONE")) : Provider.ToString();
}

bool UBR_PartySubsystem::IsCrossplayReady() const
{
	return LobbySettings.bCrossplay && LoginState == EBR_OnlineLoginState::LoggedIn
		&& (GetActiveProviderName().Equals(TEXT("EOK"), ESearchCase::IgnoreCase)
			|| GetActiveProviderName().Equals(TEXT("EOS"), ESearchCase::IgnoreCase)
			|| GetActiveProviderName().Equals(TEXT("EOSPlus"), ESearchCase::IgnoreCase));
}

void UBR_PartySubsystem::RefreshFriends()
{
	IOnlineFriendsPtr F = BRParty::FriendsApi();
	if (F && LoginState == EBR_OnlineLoginState::LoggedIn)
	{
		F->ReadFriendsList(0, BRParty::FriendsList, FOnReadFriendsListComplete::CreateUObject(this, &UBR_PartySubsystem::OnFriendsRead));
	}
}

void UBR_PartySubsystem::OnFriendsRead(int32 LocalUserNum, bool bOk, const FString& ListName, const FString& Error)
{
	IOnlineFriendsPtr F = BRParty::FriendsApi();
	if (!bOk || !F)
	{
		UE_LOG(LogBRParty, Warning, TEXT("BR party: friends list failed: %s"), *Error);
		return;
	}
	TArray<TSharedRef<FOnlineFriend>> List;
	F->GetFriendsList(0, ListName, List);
	TSet<FString> Invited;
	for (const FBR_Friend& Old : Friends)
	{
		if (Old.bInvited)
		{
			Invited.Add(Old.Id);
		}
	}
	Friends.Reset();
	for (const TSharedRef<FOnlineFriend>& Friend : List)
	{
		FBR_Friend& Out = Friends.AddDefaulted_GetRef();
		Out.Name = Friend->GetDisplayName().ToUpper();
		Out.Id = Friend->GetUserId()->ToString();
		Out.bOnline = Friend->GetPresence().bIsOnline;
		Out.bInvited = Invited.Contains(Out.Id);
	}
	Friends.StableSort([](const FBR_Friend& A, const FBR_Friend& B) { return A.bOnline != B.bOnline ? A.bOnline : A.Name < B.Name; });
}

bool UBR_PartySubsystem::IsPartyClient() const
{
	const UGameInstance* GI = GetGameInstance();
	const UWorld* World = GI ? GI->GetWorld() : nullptr;
	return World && World->GetNetMode() == NM_Client;
}

void UBR_PartySubsystem::InviteFriend(const FString& FriendId)
{
	if (LoginState != EBR_OnlineLoginState::LoggedIn)
	{
		Login();
		return;
	}
	for (FBR_Friend& F : Friends)
	{
		if (F.Id == FriendId)
		{
			F.bInvited = true;
		}
	}
	QueuedInvites.AddUnique(FriendId);
	UWorld* World = GetGameInstance()->GetWorld();
	if (World && World->GetNetMode() == NM_Standalone)
	{
		// Friends can only connect to a listening lobby: reopen it as a listen server, the session follows.
		UE_LOG(LogBRParty, Display, TEXT("BR party: reopening the lobby as host for invites"));
		UGameplayStatics::OpenLevel(World, FName(BRParty::LobbyMap), true, TEXT("listen"));
		return;
	}
	SendPendingInvites();
}

void UBR_PartySubsystem::EnsureSession()
{
	IOnlineSessionPtr S = BRParty::Sessions();
	UWorld* World = GetGameInstance()->GetWorld();
	if (!S || !World || bCreatingSession || bJoining || World->GetNetMode() != NM_ListenServer)
	{
		return;
	}
	if (S->GetNamedSession(BRParty::Session))
	{
		bSessionReady = true;
		SendPendingInvites();
		return;
	}
	IOnlineIdentityPtr Id = BRParty::Identity();
	FUniqueNetIdPtr User = Id ? Id->GetUniquePlayerId(0) : nullptr;
	if (!User.IsValid())
	{
		return;
	}
	FOnlineSessionSettings Settings;
	Settings.NumPublicConnections = 5;
	Settings.bShouldAdvertise = true;
	Settings.bAllowJoinInProgress = true;
	Settings.bAllowInvites = true;
	Settings.bUsesPresence = true;
	Settings.bAllowJoinViaPresence = true;
	Settings.bUseLobbiesIfAvailable = true;
	Settings.bUseLobbiesVoiceChatIfAvailable = true;
	Settings.bIsLANMatch = false;
	Settings.Set(SEARCH_KEYWORDS, FString(TEXT("WargroundsParty")), EOnlineDataAdvertisementType::ViaOnlineService);
	Settings.Set(FName(TEXT("BR_TeamSize")), static_cast<int32>(BR_GetTeamRosterSize(LobbySettings.TeamSize)), EOnlineDataAdvertisementType::ViaOnlineService);
	Settings.Set(FName(TEXT("BR_MapId")), LobbySettings.MapId, EOnlineDataAdvertisementType::ViaOnlineService);
	Settings.Set(FName(TEXT("BR_MapPath")), LobbySettings.MapPath, EOnlineDataAdvertisementType::ViaOnlineService);
	Settings.Set(FName(TEXT("BR_Perspective")), LobbySettings.Perspective == EBR_LobbyPerspective::FPP ? FString(TEXT("FPP")) : FString(TEXT("TPP")), EOnlineDataAdvertisementType::ViaOnlineService);
	Settings.Set(FName(TEXT("BR_Crossplay")), LobbySettings.bCrossplay, EOnlineDataAdvertisementType::ViaOnlineService);
	Settings.Set(FName(TEXT("BR_Provider")), GetActiveProviderName(), EOnlineDataAdvertisementType::ViaOnlineService);
	bCreatingSession = true;
	UE_LOG(LogBRParty, Display, TEXT("BR party: creating party lobby"));
	if (!S->CreateSession(*User, BRParty::Session, Settings))
	{
		bCreatingSession = false;
	}
}

void UBR_PartySubsystem::OnCreateSession(FName SessionName, bool bOk)
{
	bCreatingSession = false;
	bSessionReady = bOk;
	UE_LOG(LogBRParty, Display, TEXT("BR party: party lobby %s"), bOk ? TEXT("ready") : TEXT("failed"));
	if (bOk)
	{
		SendPendingInvites();
	}
}

void UBR_PartySubsystem::SendPendingInvites()
{
	IOnlineSessionPtr S = BRParty::Sessions();
	IOnlineIdentityPtr Id = BRParty::Identity();
	if (!S || !Id || !bSessionReady || QueuedInvites.Num() == 0)
	{
		return;
	}
	FUniqueNetIdPtr Me = Id->GetUniquePlayerId(0);
	for (const FString& FriendId : QueuedInvites)
	{
		FUniqueNetIdPtr Friend = Id->CreateUniquePlayerId(FriendId);
		if (Me.IsValid() && Friend.IsValid())
		{
			const bool bSent = S->SendSessionInviteToFriend(*Me, BRParty::Session, *Friend);
			UE_LOG(LogBRParty, Display, TEXT("BR party: invite to %s %s"), *FriendId, bSent ? TEXT("sent") : TEXT("failed"));
		}
	}
	QueuedInvites.Reset();
}

void UBR_PartySubsystem::OnInviteReceived(const FUniqueNetId& UserId, const FUniqueNetId& FromId, const FString& AppId, const FOnlineSessionSearchResult& Result)
{
	if (!Result.IsValid())
	{
		return;
	}
	FBR_PendingInvite& Invite = Invites.AddDefaulted_GetRef();
	Invite.From = FromId.ToString();
	for (const FBR_Friend& F : Friends)
	{
		if (F.Id == Invite.From)
		{
			Invite.From = F.Name;
		}
	}
	if (Result.Session.OwningUserName.Len() > 0 && Invite.From == FromId.ToString())
	{
		Invite.From = Result.Session.OwningUserName.ToUpper();
	}
	Invite.Result = MakeShared<FOnlineSessionSearchResult>(Result);
	UE_LOG(LogBRParty, Display, TEXT("BR party: invite from %s"), *Invite.From);
}

void UBR_PartySubsystem::OnInviteAccepted(bool bOk, int32 ControllerId, TSharedPtr<const FUniqueNetId> UserId, const FOnlineSessionSearchResult& Result)
{
	// Accepted from the Epic overlay.
	if (bOk && Result.IsValid())
	{
		JoinResult(Result);
	}
}

void UBR_PartySubsystem::AcceptInvite(int32 Index)
{
	if (Invites.IsValidIndex(Index))
	{
		const TSharedPtr<FOnlineSessionSearchResult> Result = Invites[Index].Result;
		Invites.RemoveAt(Index);
		if (Result.IsValid())
		{
			JoinResult(*Result);
		}
	}
}

void UBR_PartySubsystem::DeclineInvite(int32 Index)
{
	if (Invites.IsValidIndex(Index))
	{
		Invites.RemoveAt(Index);
	}
}

void UBR_PartySubsystem::JoinResult(const FOnlineSessionSearchResult& Result)
{
	IOnlineSessionPtr S = BRParty::Sessions();
	if (!S || bJoining)
	{
		return;
	}
	bJoining = true;
	PendingJoin = MakeShared<FOnlineSessionSearchResult>(Result);
	if (S->GetNamedSession(BRParty::Session))
	{
		// Leave our own lobby first, then join theirs.
		S->DestroySession(BRParty::Session, FOnDestroySessionCompleteDelegate::CreateWeakLambda(this, [this](FName, bool)
		{
			bSessionReady = false;
			IOnlineSessionPtr S2 = BRParty::Sessions();
			if (S2 && PendingJoin.IsValid() && !S2->JoinSession(0, BRParty::Session, *PendingJoin))
			{
				bJoining = false;
			}
		}));
		return;
	}
	if (!S->JoinSession(0, BRParty::Session, Result))
	{
		bJoining = false;
	}
}

void UBR_PartySubsystem::OnJoinSession(FName SessionName, int32 Result)
{
	bJoining = false;
	IOnlineSessionPtr S = BRParty::Sessions();
	FString Url;
	if (Result != static_cast<int32>(EOnJoinSessionCompleteResult::Success) || !S || !S->GetResolvedConnectString(SessionName, Url))
	{
		UE_LOG(LogBRParty, Warning, TEXT("BR party: join failed (%d)"), Result);
		return;
	}
	UE_LOG(LogBRParty, Display, TEXT("BR party: joining party at %s"), *Url);
	UWorld* World = GetGameInstance()->GetWorld();
	if (APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr)
	{
		PC->ClientTravel(Url, TRAVEL_Absolute);
	}
}

TArray<FString> UBR_PartySubsystem::GetPartyNames() const
{
	TArray<FString> Names;
	Names.Add(GetDisplayName());
	const UWorld* World = GetGameInstance()->GetWorld();
	const AGameStateBase* GS = World ? World->GetGameState() : nullptr;
	if (!GS || World->GetNetMode() == NM_Standalone)
	{
		return Names;
	}
	const APlayerController* PC = World->GetFirstPlayerController();
	for (const APlayerState* PS : GS->PlayerArray)
	{
		if (PS && (!PC || PS != PC->PlayerState))
		{
			Names.Add(PS->GetPlayerName().ToUpper());
		}
	}
	return Names;
}
