#include "UI/BR_LobbyModeSubsystem.h"
#include "UI/BR_LoadingScreen.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Components/Match/BR_TeamManagerComponent.h"
#include "Online/BR_PartySubsystem.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/UObjectIterator.h"

DEFINE_LOG_CATEGORY_STATIC(LogBRLobby, Log, All);

static TAutoConsoleVariable<int32> CVarBRLobbyTest(TEXT("BR.LobbyTest"), 0, TEXT("Testing: once the lobby menu is up, pick duo and press START MATCH."));

namespace BRLobby
{
	static constexpr int32 NumModes = UE_ARRAY_COUNT(BR_TeamSizeOrder);

	static void ForEachWidgetDeep(UUserWidget* Root, TFunctionRef<void(UWidget*, UUserWidget*)> Fn)
	{
		if (!Root || !Root->WidgetTree)
		{
			return;
		}
		Root->WidgetTree->ForEachWidget([&](UWidget* W)
		{
			Fn(W, Root);
			if (UUserWidget* Child = Cast<UUserWidget>(W))
			{
				ForEachWidgetDeep(Child, Fn);
			}
		});
	}

	static UButton* FindButton(UUserWidget* Root)
	{
		UButton* Found = nullptr;
		ForEachWidgetDeep(Root, [&](UWidget* W, UUserWidget*)
		{
			if (!Found)
			{
				Found = Cast<UButton>(W);
			}
		});
		return Found;
	}

	/** Drops the Blueprint event dispatcher bindings on a widget so its old click actions no longer run. */
	static void ClearDispatchers(UObject* Obj)
	{
		for (TFieldIterator<FMulticastDelegateProperty> It(Obj->GetClass()); It; ++It)
		{
			if (Cast<UBlueprintGeneratedClass>(It->GetOwnerClass()))
			{
				It->ClearDelegate(Obj);
			}
		}
	}

	static int32 CurrentIndex()
	{
		const EBR_TeamSize Size = UBR_TeamManagerComponent::ResolveTeamSize(EBR_TeamSize::Squad);
		for (int32 i = 0; i < NumModes; ++i)
		{
			if (BR_TeamSizeOrder[i] == Size)
			{
				return i;
			}
		}
		return 0;
	}
}

static FAutoConsoleCommandWithWorldAndArgs CmdBRLobbyPick(TEXT("BR.LobbyPick"), TEXT("Lobby: pick team mode 0-4 (solo, duo, trio, squad, strike team)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UBR_LobbyModeSubsystem* Lobby = World ? World->GetSubsystem<UBR_LobbyModeSubsystem>() : nullptr)
		{
			const int32 Index = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 0;
			switch (Index)
			{
			case 0: Lobby->PickSolo(); break;
			case 1: Lobby->PickDuo(); break;
			case 2: Lobby->PickTrio(); break;
			case 3: Lobby->PickSquad(); break;
			default: Lobby->PickStrike(); break;
			}
		}
	}));

static FAutoConsoleCommandWithWorld CmdBRLobbyStart(TEXT("BR.LobbyStart"), TEXT("Lobby: same as pressing START MATCH."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
	{
		if (UBR_LobbyModeSubsystem* Lobby = World ? World->GetSubsystem<UBR_LobbyModeSubsystem>() : nullptr)
		{
			Lobby->StartMatch();
		}
	}));

bool UBR_LobbyModeSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && (World->WorldType == EWorldType::Game || World->WorldType == EWorldType::PIE);
}

TStatId UBR_LobbyModeSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBR_LobbyModeSubsystem, STATGROUP_Tickables);
}

void UBR_LobbyModeSubsystem::Tick(float DeltaTime)
{
	UWorld* World = GetWorld();
	if (!World || !World->GetMapName().Contains(TEXT("Lobby")) || World->GetMapName().Contains(TEXT("BR_Lobby")))
	{
		return;
	}
	SearchCooldown -= DeltaTime;
	if (SearchCooldown > 0.f)
	{
		return;
	}
	SearchCooldown = 0.5f;
	if (HookedLobby.IsValid() && CVarBRLobbyTest.GetValueOnGameThread() > 0)
	{
		TestTime += 0.5f;
		if (TestTime >= 3.f && TestTime < 3.5f)
		{
			Pick(1);
		}
		else if (TestTime >= 7.f)
		{
			CVarBRLobbyTest->Set(0, ECVF_SetByConsole);
			StartMatch();
			return;
		}
	}
	FString Seen;
	for (TObjectIterator<UUserWidget> It; It; ++It)
	{
		UUserWidget* Widget = *It;
		if (Widget->GetWorld() != World || Widget->HasAnyFlags(RF_ClassDefaultObject) || !Widget->GetCachedWidget().IsValid())
		{
			continue;
		}
		Seen += Widget->GetClass()->GetName() + TEXT(" ");
		if (Widget->GetClass()->GetName().StartsWith(TEXT("WB_Lobby")))
		{
			if (Widget != HookedLobby.Get())
			{
				Hook(Widget);
			}
			HideOtherModes(Widget);
			return;
		}
	}
	if (++Searches % 10 == 1)
	{
		UE_LOG(LogBRLobby, Log, TEXT("BR lobby: waiting for WB_Lobby, live widgets: %s"), *Seen);
	}
}

void UBR_LobbyModeSubsystem::Hook(UUserWidget* Lobby)
{
	UPanelWidget* Box = Cast<UPanelWidget>(Lobby->GetWidgetFromName(TEXT("MultiplayerGamemodesBox")));
	if (!Box)
	{
		UE_LOG(LogBRLobby, Warning, TEXT("BR lobby: MultiplayerGamemodesBox not found in %s"), *Lobby->GetClass()->GetName());
		return;
	}
	TArray<UUserWidget*> Existing;
	for (UWidget* Child : Box->GetAllChildren())
	{
		if (UUserWidget* Card = Cast<UUserWidget>(Child))
		{
			Existing.Add(Card);
		}
	}
	if (Existing.Num() == 0)
	{
		UE_LOG(LogBRLobby, Warning, TEXT("BR lobby: no game mode cards in %s"), *Box->GetClass()->GetName());
		return;
	}
	HookedLobby = Lobby;
	while (Existing.Num() < BRLobby::NumModes)
	{
		UUserWidget* Copy = CreateWidget<UUserWidget>(Lobby->GetOwningPlayer(), Existing[0]->GetClass());
		if (!Copy)
		{
			break;
		}
		UPanelSlot* NewSlot = Box->AddChild(Copy);
		const UHorizontalBoxSlot* From = Cast<UHorizontalBoxSlot>(Existing[0]->Slot);
		if (UHorizontalBoxSlot* To = Cast<UHorizontalBoxSlot>(NewSlot))
		{
			if (From)
			{
				To->SetPadding(From->GetPadding());
				To->SetSize(From->GetSize());
				To->SetHorizontalAlignment(From->GetHorizontalAlignment());
				To->SetVerticalAlignment(From->GetVerticalAlignment());
			}
		}
		Existing.Add(Copy);
	}

	Cards.Reset();
	for (int32 i = 0; i < Existing.Num(); ++i)
	{
		UUserWidget* Card = Existing[i];
		if (i >= BRLobby::NumModes)
		{
			Card->SetVisibility(ESlateVisibility::Collapsed);
			continue;
		}
		Cards.Add(Card);
		const int32 Roster = BR_GetTeamRosterSize(BR_TeamSizeOrder[i]);
		const FText Name = FText::FromString(BR_TeamSizeName(BR_TeamSizeOrder[i]));
		const FText Players = FText::FromString(Roster == 1 ? FString(TEXT("1 Player")) : FString::Printf(TEXT("%d Players"), Roster));
		bool bNamed = false;
		BRLobby::ForEachWidgetDeep(Card, [&](UWidget* W, UUserWidget*)
		{
			UTextBlock* Text = Cast<UTextBlock>(W);
			if (!Text)
			{
				return;
			}
			const FString S = Text->GetText().ToString().TrimStartAndEnd();
			UE_LOG(LogBRLobby, Log, TEXT("BR lobby: card %d text %s = '%s'"), i, *Text->GetName(), *S);
			if (S.Contains(TEXT("Player")))
			{
				Text->SetText(Players);
			}
			else if (S.IsNumeric())
			{
				Text->SetVisibility(ESlateVisibility::Collapsed);
			}
			else if (!bNamed)
			{
				Text->SetText(Name);
				bNamed = true;
			}
		});
		BRLobby::ClearDispatchers(Card);
		if (UButton* Button = BRLobby::FindButton(Card))
		{
			Button->OnClicked.Clear();
			switch (i)
			{
			case 0: Button->OnClicked.AddDynamic(this, &UBR_LobbyModeSubsystem::PickSolo); break;
			case 1: Button->OnClicked.AddDynamic(this, &UBR_LobbyModeSubsystem::PickDuo); break;
			case 2: Button->OnClicked.AddDynamic(this, &UBR_LobbyModeSubsystem::PickTrio); break;
			case 3: Button->OnClicked.AddDynamic(this, &UBR_LobbyModeSubsystem::PickSquad); break;
			default: Button->OnClicked.AddDynamic(this, &UBR_LobbyModeSubsystem::PickStrike); break;
			}
		}
	}
	for (UWidget* Child : Box->GetAllChildren())
	{
		if (!Cards.Contains(Cast<UUserWidget>(Child)))
		{
			Child->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	// START MATCH and the section title can live in any of the lobby's on-screen widgets.
	for (TObjectIterator<UUserWidget> It; It; ++It)
	{
		UUserWidget* Root = *It;
		if (Root->GetWorld() != GetWorld() || !Root->IsInViewport())
		{
			continue;
		}
		BRLobby::ForEachWidgetDeep(Root, [&](UWidget* W, UUserWidget* Owner)
		{
			UTextBlock* Text = Cast<UTextBlock>(W);
			if (!Text)
			{
				return;
			}
			const FString S = Text->GetText().ToString().TrimStartAndEnd();
			if (S.Equals(TEXT("MULTIPLAYER ONLINE"), ESearchCase::IgnoreCase))
			{
				Text->SetText(FText::FromString(TEXT("BATTLE ROYALE")));
			}
			else if (S.Equals(TEXT("START MATCH"), ESearchCase::IgnoreCase))
			{
				UButton* Button = nullptr;
				for (UWidget* P = Text->GetParent(); P && !Button; P = P->GetParent())
				{
					Button = Cast<UButton>(P);
				}
				if (!Button && Owner != Root)
				{
					Button = BRLobby::FindButton(Owner);
					BRLobby::ClearDispatchers(Owner);
				}
				if (Button)
				{
					Button->OnClicked.Clear();
					Button->OnClicked.AddDynamic(this, &UBR_LobbyModeSubsystem::StartMatch);
					UE_LOG(LogBRLobby, Log, TEXT("BR lobby: START MATCH hooked (%s in %s)"), *Button->GetName(), *Owner->GetClass()->GetName());
				}
			}
		});
	}
	RefreshCards();
	UE_LOG(LogBRLobby, Log, TEXT("BR lobby: %d team mode cards ready"), Cards.Num());
}

void UBR_LobbyModeSubsystem::HideOtherModes(UUserWidget* Lobby)
{
	BRLobby::ForEachWidgetDeep(Lobby, [&](UWidget* W, UUserWidget* Owner)
	{
		UTextBlock* Text = Cast<UTextBlock>(W);
		if (!Text || Owner == Lobby || Cards.Contains(Owner) || !Owner->IsVisible())
		{
			return;
		}
		const FString S = Text->GetText().ToString();
		if (S.Contains(TEXT("SHOOTING"), ESearchCase::IgnoreCase) || S.Contains(TEXT("HARD-POINT"), ESearchCase::IgnoreCase)
			|| S.Contains(TEXT("QUICK PLAY"), ESearchCase::IgnoreCase) || S.Contains(TEXT("DEATH-MATCH"), ESearchCase::IgnoreCase))
		{
			Owner->SetVisibility(ESlateVisibility::Collapsed);
			UE_LOG(LogBRLobby, Log, TEXT("BR lobby: hid %s card (%s)"), *S, *Owner->GetName());
		}
	});
}

void UBR_LobbyModeSubsystem::Pick(int32 Index)
{
	const EBR_TeamSize Selected = BR_TeamSizeOrder[FMath::Clamp(Index, 0, BRLobby::NumModes - 1)];
	UBR_TeamManagerComponent::SetTeamModeOverride(Selected);
	if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (UBR_PartySubsystem* Party = GI->GetSubsystem<UBR_PartySubsystem>())
		{
			Party->SetTeamSize(Selected);
		}
	}
	RefreshCards();
}

int32 UBR_LobbyModeSubsystem::GetPickedIndex() const
{
	return BRLobby::CurrentIndex();
}

void UBR_LobbyModeSubsystem::RefreshCards()
{
	const int32 Selected = BRLobby::CurrentIndex();
	for (int32 i = 0; i < Cards.Num(); ++i)
	{
		if (UUserWidget* Card = Cards[i].Get())
		{
			Card->SetRenderOpacity(i == Selected ? 1.f : 0.55f);
			Card->SetRenderScale(i == Selected ? FVector2D(1.06f, 1.06f) : FVector2D(1.f, 1.f));
		}
	}
}

void UBR_LobbyModeSubsystem::PickSolo() { Pick(0); }
void UBR_LobbyModeSubsystem::PickDuo() { Pick(1); }
void UBR_LobbyModeSubsystem::PickTrio() { Pick(2); }
void UBR_LobbyModeSubsystem::PickSquad() { Pick(3); }
void UBR_LobbyModeSubsystem::PickStrike() { Pick(4); }

void UBR_LobbyModeSubsystem::PickFPP()
{
	if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (UBR_PartySubsystem* Party = GI->GetSubsystem<UBR_PartySubsystem>())
		{
			Party->SetPerspective(EBR_LobbyPerspective::FPP);
		}
	}
}

void UBR_LobbyModeSubsystem::PickTPP()
{
	if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (UBR_PartySubsystem* Party = GI->GetSubsystem<UBR_PartySubsystem>())
		{
			Party->SetPerspective(EBR_LobbyPerspective::TPP);
		}
	}
}

void UBR_LobbyModeSubsystem::SetMapPath(const FString& MapPath)
{
	BattleMap = MapPath;
	if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (UBR_PartySubsystem* Party = GI->GetSubsystem<UBR_PartySubsystem>())
		{
			Party->SetMap(FPaths::GetBaseFilename(MapPath), MapPath);
		}
	}
}

void UBR_LobbyModeSubsystem::StartMatch()
{
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_Client)
	{
		return;
	}
	Pick(BRLobby::CurrentIndex());
	if (UGameInstance* GI = World->GetGameInstance())
	{
		if (UBR_PartySubsystem* Party = GI->GetSubsystem<UBR_PartySubsystem>())
		{
			const FBR_LobbySettings Settings = Party->GetLobbySettings();
			if (!Settings.MapPath.IsEmpty())
			{
				BattleMap = Settings.MapPath;
			}
			const FString Perspective = Settings.Perspective == EBR_LobbyPerspective::FPP ? TEXT("FPP") : TEXT("TPP");
			BattleMap += FString::Printf(TEXT("?BRTeamSize=%d&BRMapId=%s&BRPerspective=%s&BRProvider=%s"),
				BR_GetTeamRosterSize(Settings.TeamSize), *Settings.MapId, *Perspective, *Party->GetActiveProviderName());
		}
	}
	if (APlayerController* PC = World->GetFirstPlayerController())
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->SetShowMouseCursor(false);
	}
	UE_LOG(LogBRLobby, Log, TEXT("BR lobby: starting %s match on %s"), BR_TeamSizeName(BR_TeamSizeOrder[BRLobby::CurrentIndex()]), *BattleMap);
	if (World->GetNetMode() == NM_ListenServer)
	{
		BRLoadingScreen::ShowNow();
		World->ServerTravel(BattleMap + TEXT("&listen"));
	}
	else
	{
		BRLoadingScreen::ShowNow();
		UGameplayStatics::OpenLevel(World, FName(*BattleMap), true, TEXT("listen"));
	}
}
