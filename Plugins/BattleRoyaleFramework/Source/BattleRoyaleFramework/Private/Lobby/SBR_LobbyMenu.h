#pragma once

#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SCompoundWidget.h"

class ABR_LobbyHUD;
class SScrollBox;
class SVerticalBox;
class SWidgetSwitcher;
class UTexture2D;
class UBR_PartySubsystem;
class UBR_PlayerInventorySubsystem;
struct FSlateBrush;

/** Eased 0..1 value that follows a bool, for hover / open / toggle animations. */
struct FBRAnimBool
{
	bool bOn = false;
	double T0 = -100.0;
	float From = 0.f;

	float Get(bool bWant, float Duration = 0.18f);
	float Peek(float Duration = 0.18f) const;
};

class SBR_LobbyMenu : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SBR_LobbyMenu) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ABR_LobbyHUD>, Owner)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;

	void SetTab(int32 Index);
	void OpenModeSelect(bool bOpen);
	void OpenFriends(bool bOpen);
	void OpenChat(bool bOpen);
	void AddChatLine(const FString& Line);

private:
	// Layout pieces.
	TSharedRef<SWidget> MakeTopBar();
	TSharedRef<SWidget> MakeBottomNav();
	TSharedRef<SWidget> MakeChatLine();
	TSharedRef<SWidget> MakePlayTab();
	TSharedRef<SWidget> MakeCharacterTab();
	TSharedRef<SWidget> MakeInventoryTab();
	TSharedRef<SWidget> MakeShopTab();
	TSharedRef<SWidget> MakeCratesTab();
	TSharedRef<SWidget> MakeSettingsTab();
	TSharedRef<SWidget> MakeVoiceRow();
	TSharedRef<SWidget> MakeChat();
	TSharedRef<SWidget> MakeNameplates();
	TSharedRef<SWidget> MakeFriendsDrawer();
	TSharedRef<SWidget> MakeInvitePopup();
	TSharedRef<SWidget> MakeModeSelect();
	TSharedRef<SWidget> MakeSearchOverlay();
	TSharedRef<SWidget> MakeToast();

	// Building blocks.
	TSharedRef<SWidget> Reveal(float Delay, FVector2D From, TSharedRef<SWidget> Content) const;
	TSharedRef<SWidget> MainTab(int32 Index, const FString& Label, int32 Target);
	TSharedRef<SWidget> Pill(TAttribute<FText> Label, TFunction<bool()> IsActive, TFunction<void()> OnClick, float Width, float Height, int32 FontSize,
		TFunction<bool()> IsEnabled = nullptr);
	TSharedRef<SWidget> Toggle(const FString& Label, TFunction<bool()> Get, TFunction<void(bool)> Set);
	TSharedRef<SWidget> StartButton();
	TSharedRef<SWidget> CheckMark(float Size, FLinearColor Color) const;
	TSharedRef<SWidget> CompactToggle(const FString& Label, TFunction<bool()> Get, TFunction<void(bool)> Set);
	TSharedRef<SWidget> Banner(const FString& Title, const FString& Sub, FLinearColor Color, float Delay);
	TSharedRef<SWidget> MapImage(bool bFit = false) const;

	void RebuildFriends();
	void RebuildInvites();
	void RebuildChat();
	void ShowToast(const FString& Text);
	void PickMode(int32 Index);
	int32 GetMode() const;
	void CycleSkin(int32 Dir);
	void BeginSearch();
	void CancelSearch();
	FText GetModeLine() const;
	UBR_PartySubsystem* Party() const;
	UBR_PlayerInventorySubsystem* Inventory() const;

	TWeakObjectPtr<ABR_LobbyHUD> Owner;
	TSharedPtr<SWidgetSwitcher> Tabs;
	TSharedPtr<SVerticalBox> FriendsBox;
	TSharedPtr<SVerticalBox> InviteBox;
	TSharedPtr<SVerticalBox> ChatBox;
	TSharedPtr<SScrollBox> ChatScroll;
	TSharedPtr<SWidget> ChatInput;
	int32 Tab = 0;
	/** 0 idle, 1 searching, 2 match found, 3 travelling. */
	int32 SearchState = 0;
	double SearchStart = 0.0;
	double OpenTime = 0.0;
	bool bFPP = false;
	bool bModeSelect = false;
	bool bFriends = false;
	bool bChat = false;
	FBRAnimBool ChatAnim;
	int32 ModeDraft = 3;
	FBRAnimBool ModeAnim;
	FBRAnimBool FriendsAnim;
	FBRAnimBool InviteAnim;
	FString Toast;
	double ToastTime = -100.0;
	TArray<FString> Chat;
	uint32 FriendsHash = 0;
	int32 InviteCount = -1;
	int32 ChatSeen = 0;
	int32 SelectedInventoryItem = 0;
	int32 CratesOwned = 3;
	int32 BattlePointsBalance = 24580;
	int32 GoldBalance = 1200;

	struct FPlate
	{
		bool bValid = false;
		bool bHuman = false;
		bool bOnScreen = false;
		FVector2D Pos = FVector2D::ZeroVector;
		FString Name;
	};
	FPlate Plates[5];

	TStrongObjectPtr<UTexture2D> MapTexture;
	TSharedPtr<FSlateBrush> MapBrush;
};
