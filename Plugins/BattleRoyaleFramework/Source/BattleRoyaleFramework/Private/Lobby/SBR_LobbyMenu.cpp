#include "SBR_LobbyMenu.h"
#include "Lobby/BR_Lobby.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Game/BR_Skins.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "Online/BR_PartySubsystem.h"
#include "Online/BR_InventorySubsystem.h"
#include "Shared/BR_Enums.h"
#include "Styling/CoreStyle.h"
#include "UI/BR_LobbyModeSubsystem.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Images/SThrobber.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCanvas.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace BRLobbyUI
{
	const FLinearColor Gold(1.f, 0.74f, 0.16f);
	const FLinearColor GoldHi(1.f, 0.85f, 0.42f);
	const FLinearColor Ink(0.025f, 0.03f, 0.04f);
	const FLinearColor Glass(0.03f, 0.04f, 0.06f, 0.74f);
	const FLinearColor GlassHi(0.12f, 0.14f, 0.19f, 0.88f);
	const FLinearColor Dim(0.64f, 0.68f, 0.75f);
	const FLinearColor Green(0.32f, 0.86f, 0.46f);
	const FLinearColor Blue(0.45f, 0.68f, 1.f);
	const FLinearColor Off(0.22f, 0.24f, 0.28f);
	const TCHAR* MapPath = TEXT("/Game/BR_UI/T_BR_Map.T_BR_Map");

	FSlateFontInfo Font(const ANSICHAR* Face, int32 Size, int32 Spacing = 0)
	{
		FSlateFontInfo F = FCoreStyle::GetDefaultFontStyle(Face, Size);
		F.LetterSpacing = Spacing;
		return F;
	}

	const FSlateBrush* White() { return FCoreStyle::Get().GetBrush("WhiteBrush"); }
	const FSlateBrush* None() { return FCoreStyle::Get().GetBrush("NoBorder"); }

	const FSlateBrush* Round(float Radius = 8.f)
	{
		static TMap<int32, TSharedPtr<FSlateRoundedBoxBrush>> Cache;
		TSharedPtr<FSlateRoundedBoxBrush>& B = Cache.FindOrAdd(FMath::RoundToInt(Radius));
		if (!B.IsValid())
		{
			B = MakeShared<FSlateRoundedBoxBrush>(FLinearColor::White, Radius);
		}
		return B.Get();
	}

	const FSlateBrush* Stroke()
	{
		static FSlateRoundedBoxBrush B(FLinearColor::Transparent, 8.f, FLinearColor(1.f, 1.f, 1.f, 0.10f), 1.f);
		return &B;
	}

	const FButtonStyle& Flat()
	{
		static const FButtonStyle Style = []()
		{
			FButtonStyle S;
			FSlateBrush Empty;
			Empty.DrawAs = ESlateBrushDrawType::NoDrawType;
			S.SetNormal(Empty).SetHovered(Empty).SetPressed(Empty).SetDisabled(Empty);
			S.SetNormalPadding(FMargin(0.f)).SetPressedPadding(FMargin(0.f));
			return S;
		}();
		return Style;
	}

	float EaseOut(float A)
	{
		A = FMath::Clamp(A, 0.f, 1.f);
		return 1.f - FMath::Pow(1.f - A, 3.f);
	}

	TOptional<FSlateRenderTransform> Move(FVector2D By)
	{
		return FSlateRenderTransform(FVector2f(By));
	}

	TOptional<FSlateRenderTransform> Scale(float S)
	{
		return FSlateRenderTransform(FScale2f(S));
	}

	FString PlayersLabel(int32 Index)
	{
		const int32 N = BR_GetTeamRosterSize(BR_TeamSizeOrder[Index]);
		return N == 1 ? FString(TEXT("1 PLAYER")) : FString::Printf(TEXT("%d PLAYERS"), N);
	}

	FString ModeName(int32 Index)
	{
		return FString(BR_TeamSizeName(BR_TeamSizeOrder[Index])).ToUpper();
	}
}

float FBRAnimBool::Peek(float Duration) const
{
	const float A = BRLobbyUI::EaseOut(static_cast<float>((FPlatformTime::Seconds() - T0) / FMath::Max(Duration, 0.01f)));
	return FMath::Lerp(From, bOn ? 1.f : 0.f, A);
}

float FBRAnimBool::Get(bool bWant, float Duration)
{
	if (bWant != bOn)
	{
		From = Peek(Duration);
		bOn = bWant;
		T0 = FPlatformTime::Seconds();
	}
	return Peek(Duration);
}

void SBR_LobbyMenu::Construct(const FArguments& InArgs)
{
	using namespace BRLobbyUI;
	Owner = InArgs._Owner;
	OpenTime = FPlatformTime::Seconds();
	ModeDraft = GetMode();
	if (UTexture2D* Tex = LoadObject<UTexture2D>(nullptr, MapPath))
	{
		MapTexture.Reset(Tex);
		MapBrush = MakeShared<FSlateBrush>();
		MapBrush->SetResourceObject(Tex);
		MapBrush->ImageSize = FVector2D(512.f, 512.f);
	}
	if (ABR_LobbyScene* Scene = Owner.IsValid() ? Owner->GetScene() : nullptr)
	{
		Scene->SetSquadSize(BR_GetTeamRosterSize(BR_TeamSizeOrder[GetMode()]));
	}
	Chat.Add(TEXT("SYSTEM: Welcome to Wargrounds. Invite friends from the FRIENDS panel."));

	ChildSlot
	[
		SNew(SOverlay)
		+ SOverlay::Slot()[MakeNameplates()]
		// Soft shading top and bottom so the corner widgets read over the hangar.
		+ SOverlay::Slot().VAlign(VAlign_Top)
		[
			SNew(SBox).HeightOverride(200.f)
			[
				SNew(SBorder).BorderImage(White()).BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.28f))
			]
		]
		+ SOverlay::Slot().VAlign(VAlign_Bottom)
		[
			SNew(SBox).HeightOverride(64.f)
			[
				SNew(SBorder).BorderImage(White()).BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.55f))
			]
		]
		+ SOverlay::Slot()
		[
			SAssignNew(Tabs, SWidgetSwitcher)
			+ SWidgetSwitcher::Slot()[MakePlayTab()]
			+ SWidgetSwitcher::Slot()[MakeCharacterTab()]
			+ SWidgetSwitcher::Slot()[MakeSettingsTab()]
			+ SWidgetSwitcher::Slot()[MakeInventoryTab()]
			+ SWidgetSwitcher::Slot()[MakeShopTab()]
			+ SWidgetSwitcher::Slot()[MakeCratesTab()]
		]
		+ SOverlay::Slot()[MakeTopBar()]
		+ SOverlay::Slot().VAlign(VAlign_Bottom)[MakeBottomNav()]
		+ SOverlay::Slot()[MakeChat()]
		+ SOverlay::Slot()[MakeFriendsDrawer()]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, 96.f, 0.f, 0.f)[MakeInvitePopup()]
		+ SOverlay::Slot()[MakeModeSelect()]
		+ SOverlay::Slot()[MakeSearchOverlay()]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, 150.f)[MakeToast()]
	];
	RebuildChat();
}

UBR_PartySubsystem* SBR_LobbyMenu::Party() const
{
	return Owner.IsValid() ? UBR_PartySubsystem::Get(Owner.Get()) : nullptr;
}

UBR_PlayerInventorySubsystem* SBR_LobbyMenu::Inventory() const
{
	return Owner.IsValid() ? UBR_PlayerInventorySubsystem::Get(Owner.Get()) : nullptr;
}

// ---------------------------------------------------------------------------------------------------------------------
// Building blocks

TSharedRef<SWidget> SBR_LobbyMenu::Reveal(float Delay, FVector2D From, TSharedRef<SWidget> Content) const
{
	auto Alpha = [this, Delay]() { return BRLobbyUI::EaseOut(static_cast<float>((FPlatformTime::Seconds() - OpenTime - Delay) / 0.55)); };
	return SNew(SBorder)
		.BorderImage(BRLobbyUI::None())
		.Padding(0.f)
		.ColorAndOpacity_Lambda([Alpha]() { return FLinearColor(1.f, 1.f, 1.f, Alpha()); })
		.RenderTransform_Lambda([Alpha, From]() { return BRLobbyUI::Move(From * (1.f - Alpha())); })
		[
			Content
		];
}

TSharedRef<SWidget> SBR_LobbyMenu::CheckMark(float Size, FLinearColor Color) const
{
	using namespace BRLobbyUI;
	const float T = FMath::Max(2.f, Size * 0.13f);
	auto Bar = [T](float Len, float X, float Y, float Deg)
	{
		return SNew(SBox).WidthOverride(Len).HeightOverride(T)
			.RenderTransformPivot(FVector2D(0.f, 0.5f))
			.RenderTransform(FSlateRenderTransform(FQuat2f(FMath::DegreesToRadians(Deg)), FVector2f(X, Y)))
			[
				SNew(SBorder).BorderImage(Round(T * 0.5f)).BorderBackgroundColor(FLinearColor::White)
			];
	};
	return SNew(SBox).WidthOverride(Size).HeightOverride(Size)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()[SNew(SBorder).BorderImage(Round(Size * 0.5f)).BorderBackgroundColor(Color)]
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top)[Bar(Size * 0.26f, Size * 0.24f, Size * 0.46f, 45.f)]
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top)[Bar(Size * 0.44f, Size * 0.39f, Size * 0.64f, -50.f)]
		];
}

TSharedRef<SWidget> SBR_LobbyMenu::Pill(TAttribute<FText> Label, TFunction<bool()> IsActive, TFunction<void()> OnClick, float Width, float Height, int32 FontSize,
	TFunction<bool()> IsEnabled)
{
	using namespace BRLobbyUI;
	TSharedRef<TWeakPtr<SWidget>> Self = MakeShared<TWeakPtr<SWidget>>();
	TSharedRef<FBRAnimBool> HoverA = MakeShared<FBRAnimBool>();
	TSharedRef<FBRAnimBool> ActA = MakeShared<FBRAnimBool>();
	auto Hot = [Self, HoverA]() { const TSharedPtr<SWidget> W = Self->Pin(); return HoverA->Get(W.IsValid() && W->IsHovered() && W->IsEnabled(), 0.14f); };
	auto Act = [IsActive, ActA]() { return ActA->Get(IsActive && IsActive(), 0.22f); };
	auto Enabled = [IsEnabled]() { return !IsEnabled || IsEnabled(); };
	TSharedRef<SButton> Button = SNew(SButton)
		.ButtonStyle(&Flat())
		.IsEnabled_Lambda(Enabled)
		.OnClicked_Lambda([OnClick]() { if (OnClick) { OnClick(); } return FReply::Handled(); })
		.RenderTransformPivot(FVector2D(0.5f, 0.5f))
		.RenderTransform_Lambda([Hot]() { return Scale(1.f + 0.035f * Hot()); })
		[
			SNew(SBox).WidthOverride(Width).HeightOverride(Height)
			[
				SNew(SOverlay)
				+ SOverlay::Slot()
				[
					SNew(SBorder).BorderImage(Round(FMath::Min(10.f, Height * 0.5f)))
					.BorderBackgroundColor_Lambda([Hot, Act, Enabled]()
					{
						FLinearColor C = FMath::Lerp(Glass, GlassHi, Hot());
						C = FMath::Lerp(C, FMath::Lerp(Gold, GoldHi, Hot()), Act());
						if (!Enabled())
						{
							C.A *= 0.45f;
						}
						return C;
					})
				]
				+ SOverlay::Slot()[SNew(SBorder).BorderImage(Stroke())]
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(8.f, 0.f)
				[
					SNew(STextBlock).Text(Label).Font(Font("Bold", FontSize, 120)).Justification(ETextJustify::Center)
					.ColorAndOpacity_Lambda([Act, Enabled]() { return FMath::Lerp(Enabled() ? FLinearColor::White : Dim, Ink, Act()); })
				]
			]
		];
	*Self = Button;
	return Button;
}

TSharedRef<SWidget> SBR_LobbyMenu::Toggle(const FString& Label, TFunction<bool()> Get, TFunction<void(bool)> Set)
{
	using namespace BRLobbyUI;
	TSharedRef<TWeakPtr<SWidget>> Self = MakeShared<TWeakPtr<SWidget>>();
	TSharedRef<FBRAnimBool> HoverA = MakeShared<FBRAnimBool>();
	TSharedRef<FBRAnimBool> OnA = MakeShared<FBRAnimBool>();
	auto Hot = [Self, HoverA]() { const TSharedPtr<SWidget> W = Self->Pin(); return HoverA->Get(W.IsValid() && W->IsHovered(), 0.14f); };
	auto On = [Get, OnA]() { return OnA->Get(Get && Get(), 0.24f); };
	TSharedRef<SButton> Button = SNew(SButton)
		.ButtonStyle(&Flat())
		.OnClicked_Lambda([this, Get, Set, Label]()
		{
			const bool bNew = !(Get && Get());
			if (Set)
			{
				Set(bNew);
			}
			ShowToast(FString::Printf(TEXT("%s  %s"), *Label, bNew ? TEXT("ON") : TEXT("OFF")));
			return FReply::Handled();
		})
		.RenderTransformPivot(FVector2D(0.5f, 0.5f))
		.RenderTransform_Lambda([Hot]() { return Scale(1.f + 0.03f * Hot()); })
		[
			SNew(SBox).WidthOverride(176.f).HeightOverride(50.f)
			[
				SNew(SOverlay)
				+ SOverlay::Slot()
				[
					SNew(SBorder).BorderImage(Round(10.f))
					.BorderBackgroundColor_Lambda([Hot]() { return FMath::Lerp(Glass, GlassHi, Hot()); })
				]
				+ SOverlay::Slot()[SNew(SBorder).BorderImage(Stroke())]
				+ SOverlay::Slot().Padding(14.f, 0.f, 12.f, 0.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock).Text(FText::FromString(Label)).Font(Font("Bold", 14, 150)).ColorAndOpacity(FLinearColor::White)
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock).Font(Font("Bold", 11, 200))
							.Text_Lambda([Get]() { return FText::FromString(Get && Get() ? TEXT("ON") : TEXT("OFF")); })
							.ColorAndOpacity_Lambda([On]() { return FMath::Lerp(Dim, Green, On()); })
						]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(SBox).WidthOverride(46.f).HeightOverride(26.f)
						[
							SNew(SOverlay)
							+ SOverlay::Slot()
							[
								SNew(SBorder).BorderImage(Round(13.f))
								.BorderBackgroundColor_Lambda([On]() { return FMath::Lerp(Off, Green, On()); })
							]
							+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(4.f, 0.f, 0.f, 0.f)
							[
								SNew(SBox).WidthOverride(18.f).HeightOverride(18.f)
								.RenderTransform_Lambda([On]() { return Move(FVector2D(20.f * On(), 0.f)); })
								[
									SNew(SBorder).BorderImage(Round(9.f)).BorderBackgroundColor(FLinearColor::White)
								]
							]
						]
					]
				]
			]
		];
	*Self = Button;
	return Button;
}

TSharedRef<SWidget> SBR_LobbyMenu::MainTab(int32 Index, const FString& Label, int32 Target)
{
	using namespace BRLobbyUI;
	TSharedRef<TWeakPtr<SWidget>> Self = MakeShared<TWeakPtr<SWidget>>();
	TSharedRef<FBRAnimBool> HoverA = MakeShared<FBRAnimBool>();
	TSharedRef<FBRAnimBool> ActA = MakeShared<FBRAnimBool>();
	auto Hot = [Self, HoverA]() { const TSharedPtr<SWidget> W = Self->Pin(); return HoverA->Get(W.IsValid() && W->IsHovered(), 0.14f); };
	auto Act = [this, Target, ActA]() { return ActA->Get(Target >= 0 && Tab == Target, 0.28f); };
	TSharedRef<SButton> Button = SNew(SButton)
		.ButtonStyle(&Flat())
		.OnClicked_Lambda([this, Target, Label]()
		{
			if (Target >= 0)
			{
				SetTab(Target);
			}
			else
			{
				ShowToast(Label + TEXT("  -  COMING SOON"));
			}
			return FReply::Handled();
		})
		[
			SNew(SBox).Padding(FMargin(16.f, 0.f)).HeightOverride(64.f)
			[
				SNew(SOverlay)
				+ SOverlay::Slot().VAlign(VAlign_Center)
				[
					SNew(STextBlock).Text(FText::FromString(Label)).Font(Font("Bold", 15, 150))
					.ColorAndOpacity_Lambda([Hot, Act]() { return FMath::Lerp(FMath::Lerp(Dim, FLinearColor::White, Hot() * 0.7f), FLinearColor::White, Act()); })
				]
				+ SOverlay::Slot().VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, 12.f)
				[
					SNew(SBox).HeightOverride(3.f)
					.RenderTransformPivot(FVector2D(0.5f, 0.5f))
					.RenderTransform_Lambda([Act, Hot]() { return TOptional<FSlateRenderTransform>(FSlateRenderTransform(FScale2f(FMath::Max(Act(), Hot() * 0.35f), 1.f))); })
					[
						SNew(SBorder).BorderImage(Round(1.5f))
						.BorderBackgroundColor_Lambda([Act]() { return FMath::Lerp(FLinearColor(1.f, 1.f, 1.f, 0.6f), Gold, Act()); })
					]
				]
			]
		];
	*Self = Button;
	return Button;
}

TSharedRef<SWidget> SBR_LobbyMenu::StartButton()
{
	using namespace BRLobbyUI;
	TSharedRef<TWeakPtr<SWidget>> Self = MakeShared<TWeakPtr<SWidget>>();
	TSharedRef<FBRAnimBool> HoverA = MakeShared<FBRAnimBool>();
	auto Hot = [Self, HoverA]() { const TSharedPtr<SWidget> W = Self->Pin(); return HoverA->Get(W.IsValid() && W->IsHovered() && W->IsEnabled(), 0.14f); };
	auto IsClient = [this]() { const UBR_PartySubsystem* P = Party(); return P && P->IsPartyClient(); };
	auto Pulse = []() { return 0.5f + 0.5f * FMath::Sin(static_cast<float>(FPlatformTime::Seconds()) * 3.2f); };
	TSharedRef<SButton> Button = SNew(SButton)
		.ButtonStyle(&Flat())
		.IsEnabled_Lambda([IsClient]() { return !IsClient(); })
		.OnClicked_Lambda([this]() { BeginSearch(); return FReply::Handled(); })
		.RenderTransformPivot(FVector2D(0.5f, 0.5f))
		.RenderTransform_Lambda([Hot]() { return Scale(1.f + 0.025f * Hot()); })
		[
			SNew(SBox).WidthOverride(330.f).HeightOverride(104.f)
			[
				SNew(SOverlay)
				// Breathing glow behind the button.
				+ SOverlay::Slot()
				[
					SNew(SBorder).BorderImage(Round(14.f))
					.RenderTransformPivot(FVector2D(0.5f, 0.5f))
					.RenderTransform_Lambda([Pulse]() { return TOptional<FSlateRenderTransform>(FSlateRenderTransform(FScale2f(1.f + 0.035f * Pulse(), 1.f + 0.12f * Pulse()))); })
					.BorderBackgroundColor_Lambda([Pulse, IsClient]() { return FLinearColor(Gold.R, Gold.G, Gold.B, IsClient() ? 0.f : 0.10f + 0.22f * (1.f - Pulse())); })
				]
				+ SOverlay::Slot()
				[
					SNew(SBorder).BorderImage(Round(12.f))
					.BorderBackgroundColor_Lambda([Hot, IsClient]() { return IsClient() ? FLinearColor(0.25f, 0.27f, 0.3f, 0.9f) : FMath::Lerp(Gold, GoldHi, Hot()); })
				]
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SNew(STextBlock).Font(Font("Bold", 44, 300))
						.Text_Lambda([IsClient]() { return FText::FromString(IsClient() ? TEXT("READY") : TEXT("START")); })
						.ColorAndOpacity_Lambda([IsClient]() { return IsClient() ? FLinearColor::White : Ink; })
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SNew(STextBlock).Font(Font("Bold", 12, 200))
						.Visibility_Lambda([IsClient]() { return IsClient() ? EVisibility::Visible : EVisibility::Collapsed; })
						.Text(FText::FromString(TEXT("WAITING FOR SQUAD LEADER")))
						.ColorAndOpacity_Lambda([IsClient]() { return IsClient() ? Dim : FLinearColor(0.2f, 0.14f, 0.03f); })
					]
				]
			]
		];
	*Self = Button;
	return Button;
}

TSharedRef<SWidget> SBR_LobbyMenu::MapImage(bool bFit) const
{
	// The map texture is square: crop (or letterbox) it instead of stretching.
	return SNew(SScaleBox)
		.Stretch(bFit ? EStretch::ScaleToFit : EStretch::ScaleToFill)
		.Clipping(EWidgetClipping::ClipToBounds)
		[
			SNew(SImage).Image(MapBrush.IsValid() ? MapBrush.Get() : BRLobbyUI::White())
		];
}

TSharedRef<SWidget> SBR_LobbyMenu::CompactToggle(const FString& Label, TFunction<bool()> Get, TFunction<void(bool)> Set)
{
	using namespace BRLobbyUI;
	TSharedRef<TWeakPtr<SWidget>> Self = MakeShared<TWeakPtr<SWidget>>();
	TSharedRef<FBRAnimBool> HoverA = MakeShared<FBRAnimBool>();
	TSharedRef<FBRAnimBool> OnA = MakeShared<FBRAnimBool>();
	auto Hot = [Self, HoverA]() { const TSharedPtr<SWidget> W = Self->Pin(); return HoverA->Get(W.IsValid() && W->IsHovered(), 0.14f); };
	auto On = [Get, OnA]() { return OnA->Get(Get && Get(), 0.22f); };
	const FLinearColor Red(0.95f, 0.32f, 0.30f);
	TSharedRef<SButton> Button = SNew(SButton)
		.ButtonStyle(&Flat())
		.OnClicked_Lambda([this, Get, Set, Label]()
		{
			const bool bNew = !(Get && Get());
			if (Set)
			{
				Set(bNew);
			}
			ShowToast(FString::Printf(TEXT("%s  %s"), *Label, bNew ? TEXT("ON") : TEXT("OFF")));
			return FReply::Handled();
		})
		.RenderTransformPivot(FVector2D(0.5f, 0.5f))
		.RenderTransform_Lambda([Hot]() { return Scale(1.f + 0.05f * Hot()); })
		[
			SNew(SBox).WidthOverride(64.f).HeightOverride(44.f)
			[
				SNew(SOverlay)
				+ SOverlay::Slot()
				[
					SNew(SBorder).BorderImage(Round(22.f))
					.BorderBackgroundColor_Lambda([Hot, On, Red]() { return FMath::Lerp(FMath::Lerp(FLinearColor(0.35f, 0.08f, 0.08f, 0.8f), Glass, On()), GlassHi, Hot() * 0.6f); })
				]
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(STextBlock).Text(FText::FromString(Label)).Font(Font("Bold", 13, 100))
					.ColorAndOpacity_Lambda([On, Red]() { return FMath::Lerp(Red, FLinearColor::White, On()); })
				]
				// Slash across the label when muted.
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(SBox).WidthOverride(40.f).HeightOverride(2.5f)
					.RenderTransformPivot(FVector2D(0.5f, 0.5f))
					.RenderTransform_Lambda([On]() { return TOptional<FSlateRenderTransform>(FSlateRenderTransform(FScale2f(1.f - On(), 1.f)).Concatenate(FSlateRenderTransform(FQuat2f(FMath::DegreesToRadians(-25.f))))); })
					[
						SNew(SBorder).BorderImage(Round(1.f)).BorderBackgroundColor(Red)
					]
				]
				+ SOverlay::Slot().VAlign(VAlign_Bottom).HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 5.f)
				[
					SNew(SBox).WidthOverride(6.f).HeightOverride(6.f)
					[
						SNew(SBorder).BorderImage(Round(3.f)).BorderBackgroundColor_Lambda([On, Red]() { return FMath::Lerp(Red, Green, On()); })
					]
				]
			]
		];
	*Self = Button;
	return Button;
}

TSharedRef<SWidget> SBR_LobbyMenu::Banner(const FString& Title, const FString& Sub, FLinearColor Color, float Delay)
{
	using namespace BRLobbyUI;
	TSharedRef<TWeakPtr<SWidget>> Self = MakeShared<TWeakPtr<SWidget>>();
	TSharedRef<FBRAnimBool> HoverA = MakeShared<FBRAnimBool>();
	auto Hot = [Self, HoverA]() { const TSharedPtr<SWidget> W = Self->Pin(); return HoverA->Get(W.IsValid() && W->IsHovered(), 0.14f); };
	TSharedRef<SButton> Button = SNew(SButton)
		.ButtonStyle(&Flat())
		.OnClicked_Lambda([this, Title]() { ShowToast(Title + TEXT("  -  COMING SOON")); return FReply::Handled(); })
		.RenderTransformPivot(FVector2D(1.f, 0.5f))
		.RenderTransform_Lambda([Hot]() { return Scale(1.f + 0.03f * Hot()); })
		[
			SNew(SBox).WidthOverride(270.f).HeightOverride(62.f)
			[
				SNew(SOverlay)
				+ SOverlay::Slot()[SNew(SBorder).BorderImage(Round(10.f)).BorderBackgroundColor(Color)]
				// Light sweep that crosses the banner every few seconds.
				+ SOverlay::Slot()
				[
					SNew(SBox).Clipping(EWidgetClipping::ClipToBounds).HAlign(HAlign_Left)
					[
						SNew(SBox).WidthOverride(60.f)
						.RenderTransform_Lambda([Delay]()
						{
							const float T = FMath::Fmod(static_cast<float>(FPlatformTime::Seconds()) + Delay * 7.f, 4.f) / 1.2f;
							return TOptional<FSlateRenderTransform>(FSlateRenderTransform(FQuat2f(0.35f), FVector2f(-80.f + 460.f * FMath::Clamp(T, 0.f, 1.f), -20.f)));
						})
						[
							SNew(SBorder).BorderImage(White()).BorderBackgroundColor(FLinearColor(1.f, 1.f, 1.f, 0.16f))
						]
					]
				]
				+ SOverlay::Slot().VAlign(VAlign_Center).Padding(18.f, 0.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Text(FText::FromString(Title)).Font(Font("Bold", 16, 150)).ColorAndOpacity(FLinearColor::White)
						.ShadowOffset(FVector2D(1.f, 1.f)).ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.5f))
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Text(FText::FromString(Sub)).Font(Font("Bold", 11, 250)).ColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, 0.8f))
					]
				]
			]
		];
	*Self = Button;
	return Reveal(Delay, FVector2D(40.f, 0.f), Button);
}

// ---------------------------------------------------------------------------------------------------------------------
// Layout

TSharedRef<SWidget> SBR_LobbyMenu::MakeTopBar()
{
	using namespace BRLobbyUI;
	auto Chip = [](const FString& Currency, const FString& Value, FLinearColor TagColor)
	{
		return SNew(SBorder).BorderImage(Round(16.f)).BorderBackgroundColor(Glass).Padding(FMargin(12.f, 6.f, 14.f, 6.f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 8.f, 0.f)
				[
					SNew(SBorder).BorderImage(Round(4.f)).BorderBackgroundColor(TagColor).Padding(FMargin(5.f, 1.f))
					[
						SNew(STextBlock).Text(FText::FromString(Currency)).Font(Font("Bold", 11, 50)).ColorAndOpacity(Ink)
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(STextBlock).Text(FText::FromString(Value)).Font(Font("Bold", 17, 50)).ColorAndOpacity(FLinearColor::White)
				]
			];
	};

	TSharedRef<SHorizontalBox> Squad = SNew(SHorizontalBox);
	for (int32 i = 0; i < ABR_LobbyScene::MaxSlots; ++i)
	{
		Squad->AddSlot().AutoWidth().Padding(0.f, 0.f, 6.f, 0.f)
		[
			SNew(SBox).Visibility_Lambda([this, i]() { return Plates[i].bValid ? EVisibility::Visible : EVisibility::Collapsed; })
			[
				SNew(SButton).ButtonStyle(&Flat())
				.OnClicked_Lambda([this, i]() { if (!Plates[i].bHuman) { OpenFriends(true); } return FReply::Handled(); })
				[
					SNew(SBox).WidthOverride(46.f).HeightOverride(46.f)
					[
						SNew(SOverlay)
						+ SOverlay::Slot()
						[
							SNew(SBorder).BorderImage(Round(6.f))
							.BorderBackgroundColor_Lambda([this, i]() { return i == 0 ? Gold : (Plates[i].bHuman ? Blue : FLinearColor(1.f, 1.f, 1.f, 0.25f)); })
						]
						+ SOverlay::Slot().Padding(2.f)
						[
							SNew(SBorder).BorderImage(Round(5.f)).BorderBackgroundColor(FLinearColor(0.05f, 0.06f, 0.08f, 0.92f))
							.HAlign(HAlign_Center).VAlign(VAlign_Center)
							[
								SNew(STextBlock).Font(Font("Bold", 18))
								.Text_Lambda([this, i]() { return FText::FromString(Plates[i].bHuman ? Plates[i].Name.Left(1) : FString(TEXT("+"))); })
								.ColorAndOpacity_Lambda([this, i]() { return Plates[i].bHuman ? FLinearColor::White : Dim; })
							]
						]
					]
				]
			]
		];
	}

	return SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(30.f, 22.f, 0.f, 0.f)
		[
			Reveal(0.f, FVector2D(-40.f, 0.f),
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 12.f, 0.f)
					[
						SNew(SBox).WidthOverride(58.f).HeightOverride(58.f)
						[
							SNew(SOverlay)
							+ SOverlay::Slot()[SNew(SBorder).BorderImage(Round(29.f)).BorderBackgroundColor(Gold)]
							+ SOverlay::Slot().Padding(3.f)
							[
								SNew(SBorder).BorderImage(Round(26.f)).BorderBackgroundColor(Ink).HAlign(HAlign_Center).VAlign(VAlign_Center)
								[
									SNew(STextBlock).Font(Font("Bold", 24)).ColorAndOpacity(Gold)
									.Text_Lambda([this]() { const UBR_PartySubsystem* P = Party(); return FText::FromString((P ? P->GetDisplayName() : FString(TEXT("P"))).Left(1)); })
								]
							]
						]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock).Font(Font("Bold", 22, 250)).ColorAndOpacity(FLinearColor::White)
							.ShadowOffset(FVector2D(1.f, 1.f)).ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.6f))
							.Text_Lambda([this]() { const UBR_PartySubsystem* P = Party(); return FText::FromString(P ? P->GetDisplayName() : FString(FPlatformProcess::UserName()).ToUpper()); })
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock).Font(Font("Bold", 11, 300))
							.Text_Lambda([this]() { const UBR_PartySubsystem* P = Party(); return FText::FromString(P ? P->GetStatusLine() : FString(TEXT("OFFLINE"))); })
							.ColorAndOpacity_Lambda([this]() { const UBR_PartySubsystem* P = Party(); return P && P->GetLoginState() == UBR_PartySubsystem::ELogin::LoggedIn ? Green : Dim; })
						]
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 12.f, 0.f, 0.f)[Squad]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 10.f, 0.f, 0.f)
				[
					Pill(FText::FromString(TEXT("FIND TEAMMATES")), nullptr, [this]() { OpenFriends(true); }, 200.f, 38.f, 13)
				])
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, 20.f, 0.f, 0.f)
		[
			Reveal(0.05f, FVector2D(0.f, -30.f),
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					SNew(STextBlock).Text(FText::FromString(TEXT("WARGROUNDS"))).Font(Font("Bold", 24, 350)).ColorAndOpacity(FLinearColor::White)
					.ShadowOffset(FVector2D(1.f, 2.f)).ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.6f))
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					SNew(STextBlock).Text(FText::FromString(TEXT("BATTLE ROYALE"))).Font(Font("Bold", 10, 700)).ColorAndOpacity(Gold)
				])
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0.f, 22.f, 30.f, 0.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
			[
				Reveal(0.f, FVector2D(40.f, 0.f),
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)[Chip(TEXT("BP"), TEXT("24,580"), Gold)]
					+ SHorizontalBox::Slot().AutoWidth()[Chip(TEXT("G"), TEXT("1,200"), Blue)])
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0.f, 12.f, 0.f, 0.f)
			[
				Reveal(0.08f, FVector2D(40.f, 0.f),
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)
					[
						Pill(TAttribute<FText>::CreateLambda([this]()
						{
							int32 Online = 0;
							if (const UBR_PartySubsystem* P = Party())
							{
								for (const FBR_Friend& F : P->GetFriends())
								{
									Online += F.bOnline ? 1 : 0;
								}
							}
							return FText::FromString(FString::Printf(TEXT("FRIENDS\n%d ONLINE"), Online));
						}), [this]() { return bFriends; }, [this]() { OpenFriends(!bFriends); }, 94.f, 58.f, 12)
					]
					+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)
					[
						Pill(FText::FromString(TEXT("CRATES")), [this]() { return Tab == 6; }, [this]() { SetTab(6); }, 94.f, 58.f, 12)
					]
					+ SHorizontalBox::Slot().AutoWidth()
					[
						Pill(FText::FromString(TEXT("SETTINGS")), [this]() { return Tab == 2; }, [this]() { SetTab(Tab == 2 ? 0 : 2); }, 94.f, 58.f, 12)
					])
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0.f, 12.f, 0.f, 0.f)
			[
				SNew(SBox).Visibility_Lambda([this]() { return Tab == 0 ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
					[
						Banner(TEXT("ROYALE PASS"), TEXT("SEASON 1  \x00B7  NEW REWARDS"), FLinearColor(0.42f, 0.24f, 0.05f, 0.92f), 0.14f)
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						Banner(TEXT("EVENT"), TEXT("IRON HARBOR WEEKEND"), FLinearColor(0.55f, 0.12f, 0.08f, 0.92f), 0.2f)
					]
				]
			]
		];
}

TSharedRef<SWidget> SBR_LobbyMenu::MakePlayTab()
{
	using namespace BRLobbyUI;
	TSharedRef<TWeakPtr<SWidget>> CardSelf = MakeShared<TWeakPtr<SWidget>>();
	TSharedRef<FBRAnimBool> CardHover = MakeShared<FBRAnimBool>();
	auto CardHot = [CardSelf, CardHover]() { const TSharedPtr<SWidget> W = CardSelf->Pin(); return CardHover->Get(W.IsValid() && W->IsHovered(), 0.16f); };
	TSharedRef<SButton> ModeButton = SNew(SButton)
		.ButtonStyle(&Flat())
		.OnClicked_Lambda([this]() { OpenModeSelect(true); return FReply::Handled(); })
		[
			SNew(SBox).HeightOverride(96.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SBox).WidthOverride(96.f).HeightOverride(96.f)
					.RenderTransformPivot(FVector2D(0.5f, 0.5f))
					.RenderTransform_Lambda([CardHot]() { return Scale(1.f + 0.03f * CardHot()); })
					[
						MapImage()
					]
				]
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(14.f, 0.f, 10.f, 0.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Text(FText::FromString(TEXT("CLASSIC  -  NORMAL"))).Font(Font("Bold", 11, 120)).ColorAndOpacity(Gold)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
					[
						SNew(STextBlock).Font(Font("Bold", 17, 60)).ColorAndOpacity(FLinearColor::White)
						.Text_Lambda([this]() { return FText::FromString(FString::Printf(TEXT("%s  \x00B7  %s"), *BRLobbyUI::ModeName(GetMode()), bFPP ? TEXT("FPP") : TEXT("TPP"))); })
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Text(FText::FromString(TEXT("WARGROUNDS ISLAND"))).Font(Font("Bold", 11, 120)).ColorAndOpacity(Dim)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f, 0.f, 0.f)
					[
						SNew(STextBlock).Text(FText::FromString(TEXT("CHANGE MODE  \x203A"))).Font(Font("Bold", 11, 250))
						.ColorAndOpacity_Lambda([CardHot]() { return FMath::Lerp(Dim, Gold, CardHot()); })
					]
				]
			]
		];
	*CardSelf = ModeButton;

	TSharedRef<FBRAnimBool> FillA = MakeShared<FBRAnimBool>();
	auto FillOn = [this, FillA]() { const UBR_PartySubsystem* P = Party(); return FillA->Get(!P || P->IsAutoFill(), 0.22f); };
	TSharedRef<SWidget> AutoFill = SNew(SButton)
		.ButtonStyle(&Flat())
		.OnClicked_Lambda([this]()
		{
			if (UBR_PartySubsystem* P = Party())
			{
				P->SetAutoFill(!P->IsAutoFill());
				ShowToast(P->IsAutoFill() ? TEXT("AUTO-FILL  ON") : TEXT("AUTO-FILL  OFF  -  SQUAD ONLY"));
			}
			return FReply::Handled();
		})
		[
			SNew(SBox).HeightOverride(40.f).Padding(FMargin(12.f, 0.f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
				[
					SNew(STextBlock).Text(FText::FromString(TEXT("AUTO-FILL"))).Font(Font("Bold", 13, 200)).ColorAndOpacity(FLinearColor::White)
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 10.f, 0.f)
				[
					SNew(STextBlock).Font(Font("Bold", 11, 200))
					.Text_Lambda([this]() { const UBR_PartySubsystem* P = Party(); return FText::FromString(!P || P->IsAutoFill() ? TEXT("ON") : TEXT("OFF")); })
					.ColorAndOpacity_Lambda([FillOn]() { return FMath::Lerp(Dim, Green, FillOn()); })
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(SBox).WidthOverride(42.f).HeightOverride(24.f)
					[
						SNew(SOverlay)
						+ SOverlay::Slot()[SNew(SBorder).BorderImage(Round(12.f)).BorderBackgroundColor_Lambda([FillOn]() { return FMath::Lerp(Off, Green, FillOn()); })]
						+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(3.f, 0.f, 0.f, 0.f)
						[
							SNew(SBox).WidthOverride(18.f).HeightOverride(18.f)
							.RenderTransform_Lambda([FillOn]() { return Move(FVector2D(18.f * FillOn(), 0.f)); })
							[
								SNew(SBorder).BorderImage(Round(9.f)).BorderBackgroundColor(FLinearColor::White)
							]
						]
					]
				]
			]
		];

	return SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(30.f, 0.f, 0.f, 78.f)
		[
			Reveal(0.15f, FVector2D(-50.f, 0.f),
				SNew(SBox).WidthOverride(330.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SBorder).BorderImage(Round(10.f)).BorderBackgroundColor(Glass).Padding(6.f)
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()[ModeButton]
							+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f, 0.f, 4.f)
							[
								SNew(SBox).HeightOverride(1.f)[SNew(SBorder).BorderImage(White()).BorderBackgroundColor(FLinearColor(1.f, 1.f, 1.f, 0.08f))]
							]
							+ SVerticalBox::Slot().AutoHeight()[AutoFill]
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)[StartButton()]
				])
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 30.f, 78.f)
		[
			// Chat is intentionally a separate page. Keeping the live chat strip here made
			// the play screen compete with the squad and map controls.
			SNew(SSpacer)
		];
}

TSharedRef<SWidget> SBR_LobbyMenu::MakeChatLine()
{
	using namespace BRLobbyUI;
	TSharedRef<TWeakPtr<SWidget>> Self = MakeShared<TWeakPtr<SWidget>>();
	TSharedRef<FBRAnimBool> HoverA = MakeShared<FBRAnimBool>();
	auto Hot = [Self, HoverA]() { const TSharedPtr<SWidget> W = Self->Pin(); return HoverA->Get(W.IsValid() && W->IsHovered(), 0.14f); };
	TSharedRef<SButton> Line = SNew(SButton)
		.ButtonStyle(&Flat())
		.OnClicked_Lambda([this]() { OpenChat(true); return FReply::Handled(); })
		[
			SNew(SBox).WidthOverride(460.f).HeightOverride(44.f)
			[
				SNew(SBorder).BorderImage(Round(22.f)).Padding(FMargin(16.f, 0.f))
				.BorderBackgroundColor_Lambda([Hot]() { return FMath::Lerp(FLinearColor(0.f, 0.f, 0.f, 0.45f), GlassHi, Hot()); })
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 10.f, 0.f)
					[
						SNew(STextBlock).Text(FText::FromString(TEXT("SQUAD"))).Font(Font("Bold", 12, 200)).ColorAndOpacity(Gold)
					]
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
					[
						SNew(STextBlock).Font(Font("Regular", 13)).ColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, 0.85f)).OverflowPolicy(ETextOverflowPolicy::Ellipsis)
						.Text_Lambda([this]() { return FText::FromString(Chat.Num() > 0 ? Chat.Last() : FString(TEXT("Tap to chat"))); })
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10.f, 0.f, 0.f, 0.f)
					[
						SNew(STextBlock).Text(FText::FromString(TEXT("CHAT  \x203A"))).Font(Font("Bold", 11, 200))
						.ColorAndOpacity_Lambda([Hot]() { return FMath::Lerp(Dim, Gold, Hot()); })
					]
				]
			]
		];
	*Self = Line;
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)
		[
			CompactToggle(TEXT("MIC"), [this]() { const UBR_PartySubsystem* P = Party(); return !P || P->IsMicOn(); },
				[this](bool b) { if (UBR_PartySubsystem* P = Party()) { P->SetMicOn(b); } })
		]
		+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 10.f, 0.f)
		[
			CompactToggle(TEXT("SPK"), [this]() { const UBR_PartySubsystem* P = Party(); return !P || P->IsSpeakerOn(); },
				[this](bool b) { if (UBR_PartySubsystem* P = Party()) { P->SetSpeakerOn(b); } })
		]
		+ SHorizontalBox::Slot().AutoWidth()[Line];
}

TSharedRef<SWidget> SBR_LobbyMenu::MakeBottomNav()
{
	using namespace BRLobbyUI;
	return SNew(SBox).HeightOverride(64.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(30.f, 0.f, 0.f, 0.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 8.f, 0.f)
				[
					SNew(SBox).WidthOverride(8.f).HeightOverride(8.f)
					[
						SNew(SBorder).BorderImage(Round(4.f)).BorderBackgroundColor(Green)
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(STextBlock).Font(Font("Bold", 12, 150)).ColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, 0.7f))
					.Text_Lambda([this]()
					{
						const FDateTime Now = FDateTime::Now();
						const UBR_PartySubsystem* P = Party();
						return FText::FromString(FString::Printf(TEXT("ASIA   |   %s   |   %02d/%02d/%02d  %02d:%02d"),
							P && P->GetLoginState() == UBR_PartySubsystem::ELogin::LoggedIn ? TEXT("EPIC ONLINE") : TEXT("LOCAL"),
							Now.GetDay(), Now.GetMonth(), Now.GetYear() % 100, Now.GetHour(), Now.GetMinute()));
					})
				]
			]
			+ SHorizontalBox::Slot().FillWidth(1.f)[SNew(SSpacer)]
			+ SHorizontalBox::Slot().AutoWidth()[MainTab(0, TEXT("LOBBY"), 0)]
			+ SHorizontalBox::Slot().AutoWidth()[MainTab(1, TEXT("CAREER"), -1)]
			+ SHorizontalBox::Slot().AutoWidth()[MainTab(2, TEXT("SEASON"), -1)]
			+ SHorizontalBox::Slot().AutoWidth()[MainTab(3, TEXT("CUSTOMIZE"), 1)]
			+ SHorizontalBox::Slot().AutoWidth()[MainTab(4, TEXT("CRATES"), 6)]
			+ SHorizontalBox::Slot().AutoWidth()[MainTab(5, TEXT("SHOP"), 5)]
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 24.f, 0.f)[MainTab(6, TEXT("INVENTORY"), 4)]
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 18.f, 0.f)
			[
				Pill(FText::FromString(TEXT("CHAT")), [this]() { return bChat; }, [this]() { OpenChat(!bChat); }, 92.f, 44.f, 12)
			]
		];
}

TSharedRef<SWidget> SBR_LobbyMenu::MakeNameplates()
{
	using namespace BRLobbyUI;
	TSharedRef<SCanvas> Canvas = SNew(SCanvas);
	for (int32 i = 0; i < ABR_LobbyScene::MaxSlots; ++i)
	{
		Canvas->AddSlot()
			.Position(TAttribute<FVector2D>::CreateLambda([this, i]() { return Plates[i].Pos; }))
			.Size(FVector2D(300.f, 96.f))
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Bottom)
		[
			SNew(SBox)
			.Visibility_Lambda([this, i]() { return Plates[i].bOnScreen && Tab == 0 && SearchState == 0 ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })
			.VAlign(VAlign_Bottom)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 6.f)
				[
					SNew(SBox).Visibility_Lambda([this, i]() { const UBR_PartySubsystem* P = Party(); return !Plates[i].bHuman && P && !P->IsAutoFill() && !P->IsPartyClient() ? EVisibility::Visible : EVisibility::Collapsed; })
					[
						Pill(FText::FromString(TEXT("+  INVITE")), nullptr, [this]() { OpenFriends(true); }, 112.f, 30.f, 12)
					]
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					SNew(SBorder).BorderImage(Round(8.f)).BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.55f)).Padding(FMargin(12.f, 6.f, 14.f, 6.f))
					.Visibility(EVisibility::HitTestInvisible)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 8.f, 0.f)
						[
							SNew(SBox).Visibility_Lambda([this, i]() { return Plates[i].bHuman ? EVisibility::Visible : EVisibility::Collapsed; })
							[
								CheckMark(18.f, Green)
							]
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[
							SNew(STextBlock).Font(Font("Bold", i == 0 ? 17 : 15, 100))
							.Text_Lambda([this, i]() { return FText::FromString(Plates[i].Name); })
							.ColorAndOpacity_Lambda([this, i]() { return Plates[i].bHuman ? FLinearColor::White : Dim; })
						]
					]
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 3.f, 0.f, 0.f)
				[
					SNew(SBox).WidthOverride(64.f).HeightOverride(3.f).Visibility(EVisibility::HitTestInvisible)
					[
						SNew(SBorder).BorderImage(Round(1.5f))
						.BorderBackgroundColor_Lambda([this, i]() { return i == 0 ? Gold : (Plates[i].bHuman ? Blue : FLinearColor(1.f, 1.f, 1.f, 0.3f)); })
					]
				]
			]
		];
	}
	return Canvas;
}

TSharedRef<SWidget> SBR_LobbyMenu::MakeVoiceRow()
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 10.f, 0.f)
		[
			Toggle(TEXT("MIC"), [this]() { const UBR_PartySubsystem* P = Party(); return !P || P->IsMicOn(); },
				[this](bool b) { if (UBR_PartySubsystem* P = Party()) { P->SetMicOn(b); } })
		]
		+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 10.f, 0.f)
		[
			Toggle(TEXT("SPEAKER"), [this]() { const UBR_PartySubsystem* P = Party(); return !P || P->IsSpeakerOn(); },
				[this](bool b) { if (UBR_PartySubsystem* P = Party()) { P->SetSpeakerOn(b); } })
		]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			Toggle(TEXT("AUTO-FILL"), [this]() { const UBR_PartySubsystem* P = Party(); return !P || P->IsAutoFill(); },
				[this](bool b) { if (UBR_PartySubsystem* P = Party()) { P->SetAutoFill(b); } })
		];
}

TSharedRef<SWidget> SBR_LobbyMenu::MakeChat()
{
	using namespace BRLobbyUI;
	auto A = [this]() { return ChatAnim.Get(bChat, 0.28f); };
	TSharedRef<SEditableTextBox> Input = SNew(SEditableTextBox)
		.Font(Font("Regular", 15))
		.HintText(FText::FromString(TEXT("Type a message and press Enter...")))
		.BackgroundColor(FLinearColor(1.f, 1.f, 1.f, 0.07f))
		.ForegroundColor(FLinearColor::White)
		.ClearKeyboardFocusOnCommit(false)
		.OnTextCommitted_Lambda([this](const FText& Text, ETextCommit::Type How)
		{
			if (How != ETextCommit::OnEnter)
			{
				return;
			}
			const FString Msg = Text.ToString().TrimStartAndEnd();
			if (!Msg.IsEmpty())
			{
				APlayerController* PC = Owner.IsValid() ? Owner->GetOwningPlayerController() : nullptr;
				if (ABR_LobbyPlayerController* LPC = Cast<ABR_LobbyPlayerController>(PC))
				{
					LPC->Server_SendChat(Msg);
				}
				else
				{
					AddChatLine(FString::Printf(TEXT("%s: %s"), FPlatformProcess::UserName(), *Msg));
				}
			}
			if (ChatInput.IsValid())
			{
				StaticCastSharedPtr<SEditableTextBox>(ChatInput)->SetText(FText::GetEmpty());
			}
		});
	ChatInput = Input;
	return SNew(SBorder)
		.BorderImage(White())
		.BorderBackgroundColor_Lambda([A]() { return FLinearColor(0.f, 0.f, 0.f, 0.6f * A()); })
		.Visibility_Lambda([this, A]() { return bChat || A() > 0.01f ? EVisibility::Visible : EVisibility::Collapsed; })
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBorder).BorderImage(None()).Padding(0.f)
			.ColorAndOpacity_Lambda([A]() { return FLinearColor(1.f, 1.f, 1.f, A()); })
			.RenderTransform_Lambda([A]() { return Move(FVector2D(0.f, 40.f * (1.f - A()))); })
			[
				SNew(SBox).WidthOverride(720.f).HeightOverride(520.f)
				[
					SNew(SBorder).BorderImage(Round(16.f)).BorderBackgroundColor(FLinearColor(0.025f, 0.03f, 0.045f, 0.97f)).Padding(24.f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
							[
								SNew(STextBlock).Text(FText::FromString(TEXT("SQUAD CHAT"))).Font(Font("Bold", 24, 250)).ColorAndOpacity(FLinearColor::White)
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 10.f, 0.f)
							[
								CompactToggle(TEXT("MIC"), [this]() { const UBR_PartySubsystem* P = Party(); return !P || P->IsMicOn(); },
									[this](bool b) { if (UBR_PartySubsystem* P = Party()) { P->SetMicOn(b); } })
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 10.f, 0.f)
							[
								CompactToggle(TEXT("SPK"), [this]() { const UBR_PartySubsystem* P = Party(); return !P || P->IsSpeakerOn(); },
									[this](bool b) { if (UBR_PartySubsystem* P = Party()) { P->SetSpeakerOn(b); } })
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
							[
								Pill(FText::FromString(TEXT("CLOSE")), nullptr, [this]() { OpenChat(false); }, 96.f, 40.f, 13)
							]
						]
						+ SVerticalBox::Slot().FillHeight(1.f)
						[
							SNew(SBorder).BorderImage(Round(10.f)).BorderBackgroundColor(FLinearColor(1.f, 1.f, 1.f, 0.04f)).Padding(14.f)
							[
								SAssignNew(ChatScroll, SScrollBox)
								+ SScrollBox::Slot()[SAssignNew(ChatBox, SVerticalBox)]
							]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 12.f, 0.f, 0.f)[Input]
					]
				]
			]
		];
}

TSharedRef<SWidget> SBR_LobbyMenu::MakeFriendsDrawer()
{
	using namespace BRLobbyUI;
	auto A = [this]() { return FriendsAnim.Peek(0.3f); };
	return SNew(SBox)
		.HAlign(HAlign_Right)
		.Padding(FMargin(0.f, 20.f, 20.f, 84.f))
		.Visibility_Lambda([this, A]() { return bFriends || A() > 0.01f ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })
		[
			SNew(SBox).WidthOverride(430.f)
			.RenderTransform_Lambda([A]() { return Move(FVector2D(470.f * (1.f - A()), 0.f)); })
			[
				SNew(SBorder).BorderImage(Round(14.f)).BorderBackgroundColor(FLinearColor(0.02f, 0.025f, 0.035f, 0.95f)).Padding(22.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("FRIENDS"))).Font(Font("Bold", 24, 250)).ColorAndOpacity(FLinearColor::White)
						]
						+ SHorizontalBox::Slot().AutoWidth()
						[
							Pill(FText::FromString(TEXT("CLOSE")), nullptr, [this]() { OpenFriends(false); }, 90.f, 34.f, 12)
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f, 0.f, 14.f)
					[
						SNew(STextBlock).Font(Font("Regular", 13)).ColorAndOpacity(Dim).AutoWrapText(true)
						.Text(FText::FromString(TEXT("Invite Epic friends to your squad. They join this lobby, and START takes the whole squad into the same match.")))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 14.f)
					[
						SNew(SBorder).BorderImage(Round(10.f)).BorderBackgroundColor(FLinearColor(1.f, 1.f, 1.f, 0.05f)).Padding(12.f)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
							[
								SNew(SVerticalBox)
								+ SVerticalBox::Slot().AutoHeight()
								[
									SNew(STextBlock).Font(Font("Bold", 15, 80)).ColorAndOpacity(FLinearColor::White)
									.Text_Lambda([this]() { const UBR_PartySubsystem* P = Party(); return FText::FromString(P ? P->GetDisplayName() : FString()); })
								]
								+ SVerticalBox::Slot().AutoHeight()
								[
									SNew(STextBlock).Font(Font("Bold", 11, 250))
									.Text_Lambda([this]() { const UBR_PartySubsystem* P = Party(); return FText::FromString(P ? FString(TEXT("EPIC ACCOUNT  \x00B7  ")) + P->GetStatusLine() : FString(TEXT("EPIC UNAVAILABLE"))); })
									.ColorAndOpacity_Lambda([this]() { const UBR_PartySubsystem* P = Party(); return P && P->GetLoginState() == UBR_PartySubsystem::ELogin::LoggedIn ? Green : Dim; })
								]
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
							[
								SNew(SBox).Visibility_Lambda([this]()
								{
									const UBR_PartySubsystem* P = Party();
									return P && P->GetLoginState() != UBR_PartySubsystem::ELogin::LoggedIn && P->GetLoginState() != UBR_PartySubsystem::ELogin::LoggingIn ? EVisibility::Visible : EVisibility::Collapsed;
								})
								[
									Pill(FText::FromString(TEXT("SIGN IN")), []() { return true; }, [this]() { if (UBR_PartySubsystem* P = Party()) { P->Login(); } }, 110.f, 36.f, 13)
								]
							]
						]
					]
					+ SVerticalBox::Slot().FillHeight(1.f)
					[
						SNew(SScrollBox)
						+ SScrollBox::Slot()[SAssignNew(FriendsBox, SVerticalBox)]
					]
				]
			]
		];
}

TSharedRef<SWidget> SBR_LobbyMenu::MakeInvitePopup()
{
	auto A = [this]() { const UBR_PartySubsystem* P = Party(); return InviteAnim.Get(P && P->GetInvites().Num() > 0, 0.35f); };
	return SNew(SBox)
		.Visibility_Lambda([A]() { return A() > 0.01f ? EVisibility::Visible : EVisibility::Collapsed; })
		.RenderTransform_Lambda([A]() { return BRLobbyUI::Move(FVector2D(0.f, -80.f * (1.f - A()))); })
		[
			SNew(SBorder).BorderImage(BRLobbyUI::None()).Padding(0.f)
			.ColorAndOpacity_Lambda([A]() { return FLinearColor(1.f, 1.f, 1.f, A()); })
			[
				SAssignNew(InviteBox, SVerticalBox)
			]
		];
}

TSharedRef<SWidget> SBR_LobbyMenu::MakeModeSelect()
{
	using namespace BRLobbyUI;
	auto A = [this]() { return ModeAnim.Get(bModeSelect, 0.3f); };
	TSharedRef<SVerticalBox> Modes = SNew(SVerticalBox);
	for (int32 i = 0; i < UE_ARRAY_COUNT(BR_TeamSizeOrder); ++i)
	{
		Modes->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 10.f)
		[
			Pill(FText::FromString(FString::Printf(TEXT("%s\n%s"), *ModeName(i), *PlayersLabel(i))), [this, i]() { return ModeDraft == i; },
				[this, i]() { ModeDraft = i; }, 320.f, 70.f, 16)
		];
	}
	auto MapCard = [this](const FString& Name, bool bLocked, float Delay)
	{
		return Reveal(Delay, FVector2D(0.f, 30.f),
			SNew(SBox).WidthOverride(214.f).HeightOverride(124.f)
			[
				SNew(SButton).ButtonStyle(&Flat())
				.OnClicked_Lambda([this, Name, bLocked]() { if (bLocked) { ShowToast(Name + TEXT("  -  COMING SOON")); } return FReply::Handled(); })
				[
					SNew(SOverlay)
					+ SOverlay::Slot()[SNew(SBorder).BorderImage(Round(10.f)).BorderBackgroundColor(bLocked ? FLinearColor(0.08f, 0.09f, 0.11f, 0.95f) : FLinearColor(0.f, 0.f, 0.f, 0.5f))]
					+ SOverlay::Slot().Padding(4.f)
					[
						SNew(SBox).Visibility(bLocked ? EVisibility::Collapsed : EVisibility::Visible)[MapImage()]
					]
					+ SOverlay::Slot().VAlign(VAlign_Bottom).Padding(4.f)
					[
						SNew(SBorder).BorderImage(White()).BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.6f)).Padding(FMargin(10.f, 5.f))
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()
							[
								SNew(STextBlock).Text(FText::FromString(Name)).Font(Font("Bold", 12, 40)).ColorAndOpacity(bLocked ? Dim : FLinearColor::White)
							]
							+ SVerticalBox::Slot().AutoHeight()
							[
								SNew(STextBlock).Text(FText::FromString(bLocked ? TEXT("COMING SOON") : TEXT("SELECTED"))).Font(Font("Bold", 10, 250)).ColorAndOpacity(bLocked ? Dim : Gold)
							]
						]
					]
					+ SOverlay::Slot()
					[
						SNew(SBorder).BorderImage(bLocked ? Stroke() : Round(10.f))
						.BorderBackgroundColor(bLocked ? FLinearColor::White : FLinearColor(Gold.R, Gold.G, Gold.B, 0.0f))
					]
				]
			]);
	};

	return SNew(SBorder)
		.BorderImage(White())
		.BorderBackgroundColor_Lambda([A]() { return FLinearColor(0.f, 0.f, 0.f, 0.78f * A()); })
		.Visibility_Lambda([this, A]() { return bModeSelect || A() > 0.01f ? EVisibility::Visible : EVisibility::Collapsed; })
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBorder).BorderImage(None()).Padding(0.f)
			.ColorAndOpacity_Lambda([A]() { return FLinearColor(1.f, 1.f, 1.f, A()); })
			.RenderTransformPivot(FVector2D(0.5f, 0.5f))
			.RenderTransform_Lambda([A]() { return Scale(0.94f + 0.06f * A()); })
			[
				SNew(SBorder).BorderImage(Round(16.f)).BorderBackgroundColor(FLinearColor(0.025f, 0.03f, 0.045f, 0.97f)).Padding(28.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 18.f)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("SELECT GAME MODE"))).Font(Font("Bold", 28, 300)).ColorAndOpacity(FLinearColor::White)
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("NORMAL  \x00B7  CLASSIC"))).Font(Font("Bold", 13, 300)).ColorAndOpacity(Gold)
						]
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 22.f, 0.f)
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 10.f)
							[
								SNew(STextBlock).Text(FText::FromString(TEXT("SQUAD SIZE"))).Font(Font("Bold", 12, 300)).ColorAndOpacity(Dim)
							]
							+ SVerticalBox::Slot().AutoHeight()[Modes]
						]
						+ SHorizontalBox::Slot().AutoWidth()
						[
							SNew(SBox).WidthOverride(880.f).HeightOverride(420.f)
							[
								SNew(SOverlay)
								+ SOverlay::Slot()[SNew(SBorder).BorderImage(Round(12.f)).BorderBackgroundColor(FLinearColor(0.035f, 0.16f, 0.30f, 1.f))]
								+ SOverlay::Slot().Padding(6.f)[MapImage(true)]
								+ SOverlay::Slot().VAlign(VAlign_Bottom).Padding(6.f)
								[
									SNew(SBorder).BorderImage(White()).BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.65f)).Padding(FMargin(22.f, 14.f))
									[
										SNew(SHorizontalBox)
										+ SHorizontalBox::Slot().FillWidth(1.f)
										[
											SNew(SVerticalBox)
											+ SVerticalBox::Slot().AutoHeight()
											[
												SNew(STextBlock).Text(FText::FromString(TEXT("WARGROUNDS ISLAND"))).Font(Font("Bold", 30, 250)).ColorAndOpacity(FLinearColor::White)
											]
											+ SVerticalBox::Slot().AutoHeight()
											[
												SNew(STextBlock).Font(Font("Bold", 13, 250)).ColorAndOpacity(Dim)
												.Text_Lambda([this]() { return FText::FromString(FString::Printf(TEXT("4 x 4 KM   \x00B7   100 PLAYERS   \x00B7   %s"), *ModeName(ModeDraft))); })
											]
										]
										+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
										[
											SNew(SBorder).BorderImage(Round(6.f)).BorderBackgroundColor(Gold).Padding(FMargin(12.f, 5.f))
											[
												SNew(STextBlock).Text(FText::FromString(TEXT("FEATURED"))).Font(Font("Bold", 12, 300)).ColorAndOpacity(Ink)
											]
										]
									]
								]
							]
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 18.f, 0.f, 0.f)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().Padding(342.f, 0.f, 8.f, 0.f)[MapCard(TEXT("WARGROUNDS ISLAND"), false, 0.f)]
						+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)[MapCard(TEXT("DUNE"), true, 0.f)]
						+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)[MapCard(TEXT("FROSTPEAK"), true, 0.f)]
						+ SHorizontalBox::Slot().AutoWidth()[MapCard(TEXT("NIGHT OPS"), true, 0.f)]
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0.f, 22.f, 0.f, 0.f)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 12.f, 0.f)
						[
							Pill(FText::FromString(TEXT("CANCEL")), nullptr, [this]() { OpenModeSelect(false); }, 180.f, 54.f, 16)
						]
						+ SHorizontalBox::Slot().AutoWidth()
						[
							Pill(FText::FromString(TEXT("CONFIRM")), []() { return true; }, [this]() { PickMode(ModeDraft); OpenModeSelect(false); }, 220.f, 54.f, 18)
						]
					]
				]
			]
		];
}

TSharedRef<SWidget> SBR_LobbyMenu::MakeCharacterTab()
{
	using namespace BRLobbyUI;
	return SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(30.f, 200.f, 0.f, 0.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock).Text(FText::FromString(TEXT("CUSTOMIZE"))).Font(Font("Bold", 26, 300)).ColorAndOpacity(FLinearColor::White)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
			[
				SNew(STextBlock).Text(FText::FromString(TEXT("Your outfit carries into the match."))).Font(Font("Regular", 15)).ColorAndOpacity(Dim)
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, 110.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				Pill(FText::FromString(TEXT("\x2039")), nullptr, [this]() { CycleSkin(-1); }, 72.f, 72.f, 28)
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12.f, 0.f)
			[
				SNew(SBox).WidthOverride(400.f).HeightOverride(72.f)
				[
					SNew(SBorder).BorderImage(Round(12.f)).BorderBackgroundColor(Glass).HAlign(HAlign_Center).VAlign(VAlign_Center)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
						[
							SNew(STextBlock).Font(Font("Bold", 24, 250)).ColorAndOpacity(FLinearColor::White)
							.Text_Lambda([]() { return FText::FromString(BRSkins::DisplayName(BRSkins::GetPlayerSkin())); })
						]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
						[
							SNew(STextBlock).Font(Font("Bold", 12, 300)).ColorAndOpacity(Gold)
							.Text_Lambda([]() { return FText::FromString(FString::Printf(TEXT("%d / %d   \x00B7   EQUIPPED"), BRSkins::GetPlayerSkin() + 1, BRSkins::Num())); })
						]
					]
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				Pill(FText::FromString(TEXT("\x203A")), nullptr, [this]() { CycleSkin(1); }, 72.f, 72.f, 28)
			]
		];
}

TSharedRef<SWidget> SBR_LobbyMenu::MakeInventoryTab()
{
	using namespace BRLobbyUI;
	const FString Items[] = { TEXT("RECON HELMET"), TEXT("IRON HARBOR VEST"), TEXT("WARGROUNDS PACK"), TEXT("TACTICAL GLOVES") };
	const FString ItemIds[] = { TEXT("recon_helmet"), TEXT("iron_harbor_vest"), TEXT("wargrounds_pack"), TEXT("tactical_gloves") };
	const FString Rarities[] = { TEXT("EPIC"), TEXT("LEGENDARY"), TEXT("RARE"), TEXT("COMMON") };
	const FLinearColor RarityColors[] = { Gold, FLinearColor(0.9f, 0.25f, 1.f), Blue, Dim };
	TSharedRef<SHorizontalBox> Cards = SNew(SHorizontalBox);
	for (int32 i = 0; i < UE_ARRAY_COUNT(Items); ++i)
	{
		Cards->AddSlot().FillWidth(1.f).Padding(0.f, 0.f, i == UE_ARRAY_COUNT(Items) - 1 ? 0.f : 12.f, 0.f)
		[
			SNew(SBorder).BorderImage(Round(12.f)).BorderBackgroundColor_Lambda([this, i]()
			{
				return SelectedInventoryItem == i ? FLinearColor(0.12f, 0.15f, 0.21f, 0.98f) : Glass;
			}).Padding(12.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SBox).HeightOverride(190.f)
					[
						SNew(SOverlay)
						+ SOverlay::Slot()[SNew(SBorder).BorderImage(Round(8.f)).BorderBackgroundColor(FLinearColor(0.06f, 0.08f, 0.12f, 1.f))]
						+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
						[
							SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("ITEM %02d"), i + 1))).Font(Font("Bold", 26, 120)).ColorAndOpacity(RarityColors[i])
						]
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 12.f, 0.f, 0.f)
				[
					SNew(STextBlock).Text(FText::FromString(Items[i])).Font(Font("Bold", 16, 80)).ColorAndOpacity(FLinearColor::White)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 12.f)
				[
					SNew(STextBlock).Text(FText::FromString(Rarities[i])).Font(Font("Bold", 11, 180)).ColorAndOpacity(RarityColors[i])
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					Pill(FText::FromString(TEXT("EQUIP")), [this, i, ItemId = ItemIds[i]]() { const UBR_PlayerInventorySubsystem* I = Inventory(); return I && I->GetEquippedItemId() == ItemId; }, [this, i, ItemId = ItemIds[i], ItemName = Items[i]]()
					{
						if (UBR_PlayerInventorySubsystem* I = Inventory(); I && I->EquipItem(ItemId))
						{
							SelectedInventoryItem = i;
							if (ABR_LobbyScene* Scene = Owner.IsValid() ? Owner->GetScene() : nullptr) Scene->SetPlayerSkin(i);
							ShowToast(FString::Printf(TEXT("%s  EQUIPPED"), *ItemName));
						}
						else
						{
							ShowToast(TEXT("ITEM NOT OWNED"));
						}
					}, 150.f, 42.f, 13)
				]
			]
		];
	}
	return SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(30.f, 165.f, 0.f, 0.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(TEXT("INVENTORY"))).Font(Font("Bold", 30, 280)).ColorAndOpacity(FLinearColor::White)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)[SNew(STextBlock).Text(FText::FromString(TEXT("LOADOUT  /  OUTFITS  /  EQUIPMENT"))).Font(Font("Bold", 12, 220)).ColorAndOpacity(Gold)]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0.f, 60.f, 0.f, 20.f)
		[
			SNew(SBorder).BorderImage(Round(16.f)).BorderBackgroundColor(FLinearColor(0.02f, 0.025f, 0.04f, 0.84f)).Padding(22.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 16.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f)[SNew(STextBlock).Text(FText::FromString(TEXT("MY ITEMS"))).Font(Font("Bold", 16, 180)).ColorAndOpacity(FLinearColor::White)]
					+ SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).Text(FText::FromString(TEXT("FILTER  ALL  -  24 ITEMS"))).Font(Font("Bold", 11, 150)).ColorAndOpacity(Dim)]
				]
				+ SVerticalBox::Slot().AutoHeight()[Cards]
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0.f, 170.f, 32.f, 0.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text_Lambda([this]() { const UBR_PlayerInventorySubsystem* I = Inventory(); return FText::FromString(FString::Printf(TEXT("BP  %d"), I ? I->GetBattlePoints() : BattlePointsBalance)); }).Font(Font("Bold", 18, 100)).ColorAndOpacity(BRLobbyUI::Gold)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)[SNew(STextBlock).Text_Lambda([this]() { const UBR_PlayerInventorySubsystem* I = Inventory(); return FText::FromString(FString::Printf(TEXT("GOLD  %d"), I ? I->GetGold() : GoldBalance)); }).Font(Font("Bold", 15, 100)).ColorAndOpacity(BRLobbyUI::Blue)]
		];
}

TSharedRef<SWidget> SBR_LobbyMenu::MakeShopTab()
{
	using namespace BRLobbyUI;
	const FString Offers[] = { TEXT("STARTER CRATE"), TEXT("HARBOR OPERATOR"), TEXT("WEAPON FINISH") };
	const int32 Prices[] = { 300, 600, 900 };
	const FString ItemIds[] = { TEXT("starter_crate"), TEXT("iron_harbor_crate"), TEXT("season_one_crate") };
	TSharedRef<SHorizontalBox> Cards = SNew(SHorizontalBox);
	for (int32 i = 0; i < UE_ARRAY_COUNT(Offers); ++i)
	{
		Cards->AddSlot().FillWidth(1.f).Padding(0.f, 0.f, i == UE_ARRAY_COUNT(Offers) - 1 ? 0.f : 16.f, 0.f)
		[
			SNew(SBorder).BorderImage(Round(14.f)).BorderBackgroundColor(Glass).Padding(16.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(220.f)[SNew(SBorder).BorderImage(Round(10.f)).BorderBackgroundColor(FLinearColor(0.08f, 0.1f, 0.15f, 1.f)).HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("OFFER %02d"), i + 1))).Font(Font("Bold", 28, 120)).ColorAndOpacity(i == 1 ? Gold : Blue)]]]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 14.f, 0.f, 0.f)[SNew(STextBlock).Text(FText::FromString(Offers[i])).Font(Font("Bold", 18, 80)).ColorAndOpacity(FLinearColor::White)]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 14.f)[SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("%d GOLD - LIMITED OFFER"), Prices[i]))).Font(Font("Bold", 11, 150)).ColorAndOpacity(Gold)]
				+ SVerticalBox::Slot().AutoHeight()[Pill(FText::FromString(TEXT("PURCHASE")), [this, Price = Prices[i]]() { const UBR_PlayerInventorySubsystem* I = Inventory(); return I && I->GetGold() >= Price; }, [this, ItemId = ItemIds[i], Offer = Offers[i]]()
				{
					UBR_PlayerInventorySubsystem* I = Inventory();
					if (I && I->PurchaseLocalItem(ItemId)) ShowToast(FString::Printf(TEXT("PURCHASED  %s"), *Offer));
					else ShowToast(TEXT("NOT ENOUGH GOLD OR ALREADY OWNED"));
				}, 180.f, 44.f, 13)]
			]
		];
	}
	return SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(30.f, 165.f, 0.f, 0.f)[SNew(SVerticalBox)+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(TEXT("SHOP"))).Font(Font("Bold", 30, 280)).ColorAndOpacity(FLinearColor::White)]+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)[SNew(STextBlock).Text(FText::FromString(TEXT("DAILY OFFERS  /  COSMETICS  /  CRATE DROPS"))).Font(Font("Bold", 12, 220)).ColorAndOpacity(Gold)]]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0.f, 70.f, 0.f, 0.f)[SNew(SBorder).BorderImage(Round(16.f)).BorderBackgroundColor(FLinearColor(0.02f, 0.025f, 0.04f, 0.84f)).Padding(22.f)[Cards]];
}

TSharedRef<SWidget> SBR_LobbyMenu::MakeCratesTab()
{
	using namespace BRLobbyUI;
	const FString Crates[] = { TEXT("IRON HARBOR CRATE"), TEXT("TACTICAL CRATE"), TEXT("SEASON 1 CRATE") };
	const FString CrateIds[] = { TEXT("iron_harbor_crate"), TEXT("starter_crate"), TEXT("season_one_crate") };
	TSharedRef<SHorizontalBox> Cards = SNew(SHorizontalBox);
	for (int32 i = 0; i < UE_ARRAY_COUNT(Crates); ++i)
	{
		Cards->AddSlot().FillWidth(1.f).Padding(0.f, 0.f, i == UE_ARRAY_COUNT(Crates) - 1 ? 0.f : 16.f, 0.f)
		[
			SNew(SBorder).BorderImage(Round(14.f)).BorderBackgroundColor(Glass).Padding(16.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(220.f)[SNew(SBorder).BorderImage(Round(10.f)).BorderBackgroundColor(FLinearColor(0.1f, 0.07f, 0.04f, 1.f)).HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(STextBlock).Text(FText::FromString(TEXT("CRATE"))).Font(Font("Bold", 32, 180)).ColorAndOpacity(Gold)]]]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 14.f, 0.f, 6.f)[SNew(STextBlock).Text(FText::FromString(Crates[i])).Font(Font("Bold", 17, 80)).ColorAndOpacity(FLinearColor::White)]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 14.f)[SNew(STextBlock).Text(FText::FromString(TEXT("3 RANDOM REWARDS - RARE DROP CHANCE"))).Font(Font("Bold", 10, 120)).ColorAndOpacity(Dim)]
				+ SVerticalBox::Slot().AutoHeight()[Pill(FText::FromString(TEXT("OPEN CRATE")), [this]() { const UBR_PlayerInventorySubsystem* I = Inventory(); return I && I->GetCrates() > 0; }, [this, CrateId = CrateIds[i], Offer = Crates[i]]()
				{
					UBR_PlayerInventorySubsystem* I = Inventory();
					const FString Reward = I ? I->OpenLocalCrate(CrateId) : FString();
					if (!Reward.IsEmpty()) ShowToast(FString::Printf(TEXT("%s OPENED - %s UNLOCKED"), *Offer, *Reward));
					else ShowToast(TEXT("NO CRATES AVAILABLE"));
				}, 180.f, 44.f, 13)]
			]
		];
	}
	return SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(30.f, 165.f, 0.f, 0.f)[SNew(SVerticalBox)+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(TEXT("CRATES"))).Font(Font("Bold", 30, 280)).ColorAndOpacity(FLinearColor::White)]+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)[SNew(STextBlock).Text_Lambda([this]() { const UBR_PlayerInventorySubsystem* I = Inventory(); return FText::FromString(FString::Printf(TEXT("YOUR CRATES  %d  -  OPEN TO REVEAL REWARDS"), I ? I->GetCrates() : CratesOwned)); }).Font(Font("Bold", 12, 220)).ColorAndOpacity(Gold)]]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0.f, 70.f, 0.f, 0.f)[SNew(SBorder).BorderImage(Round(16.f)).BorderBackgroundColor(FLinearColor(0.02f, 0.025f, 0.04f, 0.84f)).Padding(22.f)[Cards]];
}

TSharedRef<SWidget> SBR_LobbyMenu::MakeSettingsTab()
{
	using namespace BRLobbyUI;
	static const TCHAR* Levels[] = { TEXT("LOW"), TEXT("MEDIUM"), TEXT("HIGH"), TEXT("EPIC") };
	TSharedRef<SHorizontalBox> Quality = SNew(SHorizontalBox);
	for (int32 i = 0; i < 4; ++i)
	{
		Quality->AddSlot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)
		[
			Pill(FText::FromString(Levels[i]),
				[i]()
				{
					const UGameUserSettings* S = GEngine ? GEngine->GetGameUserSettings() : nullptr;
					return S && S->GetOverallScalabilityLevel() == i;
				},
				[this, i]()
				{
					if (GEngine && Owner.IsValid())
					{
						GEngine->Exec(Owner->GetWorld(), *FString::Printf(TEXT("BR.Quality %d"), i));
					}
				}, 140.f, 50.f, 15)
		];
	}
	return SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(30.f, 200.f, 0.f, 0.f)
		[
			Reveal(0.f, FVector2D(-30.f, 0.f),
				SNew(SBorder).BorderImage(Round(14.f)).BorderBackgroundColor(Glass).Padding(26.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 18.f)
					[
						SNew(STextBlock).Text(FText::FromString(TEXT("SETTINGS"))).Font(Font("Bold", 26, 300)).ColorAndOpacity(FLinearColor::White)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 10.f)
					[
						SNew(STextBlock).Text(FText::FromString(TEXT("GRAPHICS QUALITY"))).Font(Font("Bold", 13, 300)).ColorAndOpacity(Gold)
					]
					+ SVerticalBox::Slot().AutoHeight()[Quality]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 24.f, 0.f, 10.f)
					[
						SNew(STextBlock).Text(FText::FromString(TEXT("VOICE & MATCHMAKING"))).Font(Font("Bold", 13, 300)).ColorAndOpacity(Gold)
					]
					+ SVerticalBox::Slot().AutoHeight()[MakeVoiceRow()]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 28.f, 0.f, 0.f)
					[
						Pill(FText::FromString(TEXT("QUIT GAME")), nullptr,
							[this]()
							{
								if (Owner.IsValid() && Owner->GetOwningPlayerController())
								{
									Owner->GetOwningPlayerController()->ConsoleCommand(TEXT("quit"));
								}
							}, 220.f, 50.f, 15)
					]
				])
		];
}

TSharedRef<SWidget> SBR_LobbyMenu::MakeSearchOverlay()
{
	using namespace BRLobbyUI;
	return SNew(SBorder)
		.BorderImage(White())
		.BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.6f))
		.Visibility_Lambda([this]() { return SearchState == 0 ? EVisibility::Collapsed : EVisibility::Visible; })
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBorder).BorderImage(Round(16.f)).BorderBackgroundColor(FLinearColor(0.025f, 0.03f, 0.045f, 0.96f)).Padding(FMargin(64.f, 36.f))
			.RenderTransformPivot(FVector2D(0.5f, 0.5f))
			.RenderTransform_Lambda([this]() { return Scale(0.92f + 0.08f * EaseOut(static_cast<float>((FPlatformTime::Seconds() - SearchStart) / 0.35))); })
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					SNew(SCircularThrobber).Radius(20.f)
					.Visibility_Lambda([this]() { return SearchState == 1 ? EVisibility::Visible : EVisibility::Collapsed; })
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 14.f, 0.f, 0.f)
				[
					SNew(STextBlock).Font(Font("Bold", 30, 300))
					.ColorAndOpacity_Lambda([this]() { return SearchState >= 2 ? Gold : FLinearColor::White; })
					.Text_Lambda([this]() { return FText::FromString(SearchState == 1 ? TEXT("FINDING MATCH") : TEXT("MATCH FOUND")); })
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 6.f, 0.f, 0.f)
				[
					SNew(STextBlock).Font(Font("Bold", 13, 300)).ColorAndOpacity(Dim)
					.Text_Lambda([this]()
					{
						const int32 T = FMath::FloorToInt(FPlatformTime::Seconds() - SearchStart);
						return FText::FromString(FString::Printf(TEXT("%s   \x00B7   %d:%02d"), *GetModeLine().ToString(), T / 60, T % 60));
					})
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 22.f, 0.f, 0.f)
				[
					SNew(SBox).Visibility_Lambda([this]() { return SearchState == 1 ? EVisibility::Visible : EVisibility::Collapsed; })
					[
						Pill(FText::FromString(TEXT("CANCEL")), nullptr, [this]() { CancelSearch(); }, 200.f, 48.f, 14)
					]
				]
			]
		];
}

TSharedRef<SWidget> SBR_LobbyMenu::MakeToast()
{
	using namespace BRLobbyUI;
	auto A = [this]()
	{
		const float T = static_cast<float>(FPlatformTime::Seconds() - ToastTime);
		return FMath::Clamp(FMath::Min(T / 0.2f, (2.2f - T) / 0.4f), 0.f, 1.f);
	};
	return SNew(SBorder).BorderImage(Round(10.f)).BorderBackgroundColor(FLinearColor(0.02f, 0.025f, 0.035f, 0.92f)).Padding(FMargin(26.f, 12.f))
		.Visibility_Lambda([A]() { return A() > 0.f ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
		.ColorAndOpacity_Lambda([A]() { return FLinearColor(1.f, 1.f, 1.f, A()); })
		.RenderTransform_Lambda([A]() { return Move(FVector2D(0.f, 16.f * (1.f - A()))); })
		[
			SNew(STextBlock).Font(Font("Bold", 16, 250)).ColorAndOpacity(Gold)
			.Text_Lambda([this]() { return FText::FromString(Toast); })
		];
}

// ---------------------------------------------------------------------------------------------------------------------
// Dynamic content

void SBR_LobbyMenu::RebuildFriends()
{
	using namespace BRLobbyUI;
	const UBR_PartySubsystem* P = Party();
	if (!FriendsBox.IsValid())
	{
		return;
	}
	uint32 Hash = P ? GetTypeHash(static_cast<int32>(P->GetLoginState())) : 1;
	if (P)
	{
		for (const FBR_Friend& F : P->GetFriends())
		{
			Hash = HashCombine(Hash, HashCombine(GetTypeHash(F.Id), (F.bOnline ? 2u : 0u) | (F.bInvited ? 1u : 0u)));
		}
	}
	if (Hash == FriendsHash)
	{
		return;
	}
	FriendsHash = Hash;
	FriendsBox->ClearChildren();
	if (!P || P->GetFriends().Num() == 0)
	{
		const bool bIn = P && P->GetLoginState() == UBR_PartySubsystem::ELogin::LoggedIn;
		FriendsBox->AddSlot().AutoHeight().Padding(0.f, 10.f)
		[
			SNew(STextBlock).Font(Font("Regular", 14)).ColorAndOpacity(Dim).AutoWrapText(true)
			.Text(FText::FromString(bIn ? TEXT("No friends yet. Add friends in the Epic Games Launcher and they show up here.")
				: TEXT("Sign in with your Epic account to see your friends.")))
		];
		return;
	}
	for (const FBR_Friend& F : P->GetFriends())
	{
		const FString Id = F.Id;
		const bool bInvited = F.bInvited;
		FriendsBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
		[
			SNew(SBorder).BorderImage(Round(10.f)).BorderBackgroundColor(FLinearColor(1.f, 1.f, 1.f, 0.05f)).Padding(FMargin(12.f, 8.f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 12.f, 0.f)
				[
					SNew(SBox).WidthOverride(10.f).HeightOverride(10.f)
					[
						SNew(SBorder).BorderImage(Round(5.f)).BorderBackgroundColor(F.bOnline ? Green : Off)
					]
				]
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Text(FText::FromString(F.Name)).Font(Font("Bold", 15, 60)).ColorAndOpacity(F.bOnline ? FLinearColor::White : Dim)
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Text(FText::FromString(F.bOnline ? TEXT("ONLINE") : TEXT("OFFLINE"))).Font(Font("Bold", 10, 250)).ColorAndOpacity(F.bOnline ? Green : Dim)
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					Pill(FText::FromString(bInvited ? TEXT("INVITED") : TEXT("INVITE")), [bInvited]() { return !bInvited; },
						[this, Id, Name = F.Name]()
						{
							if (UBR_PartySubsystem* Sub = Party())
							{
								Sub->InviteFriend(Id);
								AddChatLine(FString::Printf(TEXT("SYSTEM: Invite sent to %s"), *Name));
							}
						}, 100.f, 34.f, 12, [bInvited]() { return !bInvited; })
				]
			]
		];
	}
}

void SBR_LobbyMenu::RebuildInvites()
{
	using namespace BRLobbyUI;
	const UBR_PartySubsystem* P = Party();
	const int32 Count = P ? P->GetInvites().Num() : 0;
	if (!InviteBox.IsValid() || Count == InviteCount)
	{
		return;
	}
	InviteCount = Count;
	if (Count == 0)
	{
		return;
	}
	InviteBox->ClearChildren();
	const FString From = P->GetInvites()[0].From;
	InviteBox->AddSlot().AutoHeight()
	[
		SNew(SBorder).BorderImage(Round(14.f)).BorderBackgroundColor(FLinearColor(0.02f, 0.025f, 0.035f, 0.96f)).Padding(FMargin(22.f, 16.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 18.f, 0.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock).Text(FText::FromString(TEXT("SQUAD INVITE"))).Font(Font("Bold", 12, 300)).ColorAndOpacity(Gold)
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("%s invited you to their squad"), *From))).Font(Font("Bold", 17, 50)).ColorAndOpacity(FLinearColor::White)
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 8.f, 0.f)
			[
				Pill(FText::FromString(TEXT("DECLINE")), nullptr, [this]() { if (UBR_PartySubsystem* S = Party()) { S->DeclineInvite(0); } }, 110.f, 42.f, 13)
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				Pill(FText::FromString(TEXT("ACCEPT")), []() { return true; }, [this]() { if (UBR_PartySubsystem* S = Party()) { S->AcceptInvite(0); } }, 120.f, 42.f, 14)
			]
		]
	];
}

void SBR_LobbyMenu::AddChatLine(const FString& Line)
{
	Chat.Add(Line);
	if (Chat.Num() > 40)
	{
		Chat.RemoveAt(0, Chat.Num() - 40);
	}
	RebuildChat();
}

void SBR_LobbyMenu::RebuildChat()
{
	using namespace BRLobbyUI;
	if (!ChatBox.IsValid())
	{
		return;
	}
	ChatBox->ClearChildren();
	for (const FString& Line : Chat)
	{
		FString Who, Msg;
		if (!Line.Split(TEXT(": "), &Who, &Msg))
		{
			Msg = Line;
		}
		const bool bSystem = Who == TEXT("SYSTEM");
		ChatBox->AddSlot().AutoHeight().Padding(0.f, 1.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)
			[
				SNew(STextBlock).Text(FText::FromString(Who.IsEmpty() ? FString() : Who + TEXT(":"))).Font(Font("Bold", 14, 60))
				.ColorAndOpacity(bSystem ? Gold : Blue)
			]
			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				SNew(STextBlock).Text(FText::FromString(Msg)).Font(Font("Regular", 14)).AutoWrapText(true)
				.ColorAndOpacity(bSystem ? Dim : FLinearColor::White)
			]
		];
	}
	if (ChatScroll.IsValid())
	{
		ChatScroll->ScrollToEnd();
	}
}

void SBR_LobbyMenu::ShowToast(const FString& Text)
{
	Toast = Text;
	ToastTime = FPlatformTime::Seconds();
}

// ---------------------------------------------------------------------------------------------------------------------

void SBR_LobbyMenu::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
	UBR_PartySubsystem* P = Party();
	ABR_LobbyScene* Scene = Owner.IsValid() ? Owner->GetScene() : nullptr;
	APlayerController* PC = Owner.IsValid() ? Owner->GetOwningPlayerController() : nullptr;
	const int32 Want = BR_GetTeamRosterSize(BR_TeamSizeOrder[GetMode()]);

	TArray<FString> Names = P ? P->GetPartyNames() : TArray<FString>{ FString(FPlatformProcess::UserName()).ToUpper() };
	const bool bAutoFill = !P || P->IsAutoFill();
	uint32 Mask = 0;
	for (int32 i = 0; i < ABR_LobbyScene::MaxSlots; ++i)
	{
		FPlate& Plate = Plates[i];
		Plate.bValid = i < Want;
		Plate.bHuman = i < Names.Num();
		Plate.Name = Plate.bHuman ? Names[i] : (bAutoFill ? FString(TEXT("AUTO-FILL")) : FString());
		if (Plate.bValid && (Plate.bHuman || bAutoFill))
		{
			Mask |= 1u << i;
		}
	}
	if (Scene)
	{
		if (Scene->GetSquadSize() != Want)
		{
			Scene->SetSquadSize(Want);
		}
		Scene->SetFilledMask(Mask);
		const float Scale = FMath::Max(AllottedGeometry.Scale, 0.01f);
		for (int32 i = 0; i < ABR_LobbyScene::MaxSlots; ++i)
		{
			FVector Head;
			FVector2D Screen;
			Plates[i].bOnScreen = Plates[i].bValid && PC && Scene->GetSlotHead(i, Head) && PC->ProjectWorldLocationToScreen(Head, Screen, false);
			if (Plates[i].bOnScreen)
			{
				Plates[i].Pos = Screen / Scale;
			}
		}
	}

	RebuildFriends();
	RebuildInvites();
	if (const ABR_LobbyPlayerController* LPC = Cast<ABR_LobbyPlayerController>(PC))
	{
		if (LPC->ChatLog.Num() > ChatSeen)
		{
			for (int32 i = ChatSeen; i < LPC->ChatLog.Num(); ++i)
			{
				Chat.Add(LPC->ChatLog[i]);
			}
			ChatSeen = LPC->ChatLog.Num();
			RebuildChat();
		}
	}

	const double T = FPlatformTime::Seconds() - SearchStart;
	if (SearchState == 1 && T > 2.6)
	{
		SearchState = 2;
	}
	else if (SearchState == 2 && T > 3.6)
	{
		SearchState = 3;
		UWorld* World = Owner.IsValid() ? Owner->GetWorld() : nullptr;
		if (UBR_LobbyModeSubsystem* Lobby = World ? World->GetSubsystem<UBR_LobbyModeSubsystem>() : nullptr)
		{
			Lobby->StartMatch();
		}
	}
}

FReply SBR_LobbyMenu::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	if (SearchState != 0)
	{
		if (Key == EKeys::Escape && SearchState == 1)
		{
			CancelSearch();
		}
		return FReply::Handled();
	}
	if (Key == EKeys::Escape)
	{
		if (bChat)
		{
			OpenChat(false);
		}
		else if (bModeSelect)
		{
			OpenModeSelect(false);
		}
		else if (bFriends)
		{
			OpenFriends(false);
		}
		else if (Tab != 0)
		{
			SetTab(0);
		}
		return FReply::Handled();
	}
	if (Key == EKeys::Enter)
	{
		if (bModeSelect)
		{
			PickMode(ModeDraft);
			OpenModeSelect(false);
		}
		else
		{
			BeginSearch();
		}
		return FReply::Handled();
	}
	if (Key == EKeys::Tab)
	{
		SetTab((Tab + 1) % 3);
		return FReply::Handled();
	}
	if (Key == EKeys::Left || Key == EKeys::Right || Key == EKeys::Up || Key == EKeys::Down)
	{
		const int32 Dir = Key == EKeys::Left || Key == EKeys::Up ? -1 : 1;
		if (bModeSelect)
		{
			ModeDraft = FMath::Clamp(ModeDraft + Dir, 0, UE_ARRAY_COUNT(BR_TeamSizeOrder) - 1);
		}
		else if (Tab == 1)
		{
			CycleSkin(Dir);
		}
		else if (Tab == 0)
		{
			PickMode(FMath::Clamp(GetMode() + Dir, 0, UE_ARRAY_COUNT(BR_TeamSizeOrder) - 1));
		}
		return FReply::Handled();
	}
	return FReply::Unhandled();
}

void SBR_LobbyMenu::SetTab(int32 Index)
{
	Tab = Index;
	if (Tabs.IsValid())
	{
		Tabs->SetActiveWidgetIndex(Index);
	}
	if (ABR_LobbyScene* Scene = Owner.IsValid() ? Owner->GetScene() : nullptr)
	{
		Scene->SetView(Index == 1 ? 1 : 0);
	}
}

void SBR_LobbyMenu::OpenModeSelect(bool bOpen)
{
	bModeSelect = bOpen;
	if (bOpen)
	{
		ModeDraft = GetMode();
		bFriends = false;
		FriendsAnim.Get(false, 0.3f);
	}
}

void SBR_LobbyMenu::OpenFriends(bool bOpen)
{
	bFriends = bOpen;
	FriendsAnim.Get(bOpen, 0.3f);
	if (bOpen)
	{
		if (UBR_PartySubsystem* P = Party())
		{
			P->RefreshFriends();
		}
	}
}

void SBR_LobbyMenu::OpenChat(bool bOpen)
{
	bChat = bOpen;
	if (bOpen)
	{
		bModeSelect = false;
		OpenFriends(false);
		RebuildChat();
		if (ChatInput.IsValid())
		{
			FSlateApplication::Get().SetKeyboardFocus(ChatInput);
		}
	}
	else
	{
		FSlateApplication::Get().SetKeyboardFocus(SharedThis(this));
	}
}

int32 SBR_LobbyMenu::GetMode() const
{
	UWorld* World = Owner.IsValid() ? Owner->GetWorld() : nullptr;
	const UBR_LobbyModeSubsystem* Lobby = World ? World->GetSubsystem<UBR_LobbyModeSubsystem>() : nullptr;
	return Lobby ? Lobby->GetPickedIndex() : 3;
}

void SBR_LobbyMenu::PickMode(int32 Index)
{
	UWorld* World = Owner.IsValid() ? Owner->GetWorld() : nullptr;
	if (UBR_LobbyModeSubsystem* Lobby = World ? World->GetSubsystem<UBR_LobbyModeSubsystem>() : nullptr)
	{
		Lobby->Pick(Index);
	}
	if (ABR_LobbyScene* Scene = Owner.IsValid() ? Owner->GetScene() : nullptr)
	{
		Scene->SetSquadSize(BR_GetTeamRosterSize(BR_TeamSizeOrder[GetMode()]));
	}
}

void SBR_LobbyMenu::CycleSkin(int32 Dir)
{
	BRSkins::SetPlayerSkin(BRSkins::GetPlayerSkin() + Dir);
	if (ABR_LobbyScene* Scene = Owner.IsValid() ? Owner->GetScene() : nullptr)
	{
		Scene->SetPlayerSkin(BRSkins::GetPlayerSkin());
	}
}

void SBR_LobbyMenu::BeginSearch()
{
	const UBR_PartySubsystem* P = Party();
	if (SearchState == 0 && !(P && P->IsPartyClient()))
	{
		SearchState = 1;
		SearchStart = FPlatformTime::Seconds();
		bModeSelect = false;
		OpenFriends(false);
	}
}

void SBR_LobbyMenu::CancelSearch()
{
	if (SearchState == 1)
	{
		SearchState = 0;
	}
}

FText SBR_LobbyMenu::GetModeLine() const
{
	return FText::FromString(FString::Printf(TEXT("%s   \x00B7   %s   \x00B7   WARGROUNDS ISLAND"), *BRLobbyUI::ModeName(GetMode()), bFPP ? TEXT("FPP") : TEXT("TPP")));
}
