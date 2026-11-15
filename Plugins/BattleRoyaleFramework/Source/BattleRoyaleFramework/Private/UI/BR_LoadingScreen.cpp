#include "UI/BR_LoadingScreen.h"
#include "Containers/Ticker.h"
#include "ContentStreaming.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Game/BR_Performance.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "MoviePlayer.h"
#include "ShaderPipelineCache.h"
#include "Styling/CoreStyle.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UObjectGlobals.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Images/SThrobber.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#include "TextureCompiler.h"
#endif

static TAutoConsoleVariable<float> CVarBRLoadingMax(TEXT("BR.LoadingMaxWait"), 90.f, TEXT("Longest the post-load streaming screen may stay up (seconds)."));
static TAutoConsoleVariable<float> CVarBRLoadingMin(TEXT("BR.LoadingMinTime"), 2.5f, TEXT("Shortest time the post-load streaming screen stays up (seconds)."));

namespace BRLoadingScreen
{
	/** Shared between the game thread and the movie player's Slate thread; plain values only. */
	struct FState
	{
		double MapStart = 0.0;
		double StreamStart = 0.0;
		double FadeStart = 0.0;
		float ExpectedLoad = 30.f;
		/** 0 = map load (movie player), 1 = streaming overlay, 2 = fading out. */
		int32 Phase = 0;
		float Progress = 0.f;
		float MaxWanting = 1.f;
		float MaxShaders = 1.f;
		int32 Wanting = 0;
		int32 Shaders = 0;
		float Preload = 1.f;
		FString MapName;
		int32 Seed = 0;
	};

	static FState GState;
	static TArray<TStrongObjectPtr<UTexture2D>> GTextures;
	static TArray<TSharedPtr<FSlateBrush>> GBrushes;
	static TSharedPtr<SWidget> GOverlay;
	static FTSTicker::FDelegateHandle GTicker;
	static FDelegateHandle GPreLoadHandle;
	static FDelegateHandle GPostLoadHandle;

	static const TCHAR* Tips[] = {
		TEXT("Land away from the flight path for a quieter start."),
		TEXT("Stay inside the white circle: the storm hurts more every phase."),
		TEXT("Bandages heal up to 75 HP. A Med Kit brings you back to full."),
		TEXT("Hold the throw button to cook a frag. The fuse is five seconds."),
		TEXT("A Molotov's fire blocks doorways and flushes out campers."),
		TEXT("Smoke grenades cover a sprint across open ground."),
		TEXT("Level 3 helmets stop a sniper headshot. Most of the time."),
		TEXT("Crouching tightens your spread. Standing still tightens it more."),
		TEXT("Energy drinks and painkillers slowly heal you and speed you up."),
		TEXT("Listen for footsteps: other players are never far away."),
		TEXT("Helicopters and jets are fast, loud and easy to spot."),
		TEXT("Fort Vanguard has the best gear. Everyone knows it."),
	};

	static FString SavePath()
	{
		return FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("BRLoadTime.txt"));
	}

	static void LoadTextures()
	{
		if (GBrushes.Num() > 0)
		{
			return;
		}
		static const TCHAR* Names[] = { TEXT("T_Load_Island"), TEXT("T_Load_City"), TEXT("T_Load_Fort"), TEXT("T_Load_Harbor"), TEXT("T_Load_Resort"), TEXT("T_Load_Crater") };
		for (const TCHAR* Name : Names)
		{
			const FString Path = FString::Printf(TEXT("/Game/UI/Loading/%s.%s"), Name, Name);
			if (UTexture2D* Tex = LoadObject<UTexture2D>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet))
			{
#if WITH_EDITOR
				FTextureCompilingManager::Get().FinishCompilation({ Tex });
#endif
				GTextures.Emplace(Tex);
				TSharedPtr<FSlateBrush> Brush = MakeShared<FSlateBrush>();
				Brush->SetResourceObject(Tex);
				Brush->ImageSize = FVector2D(Tex->GetSizeX(), Tex->GetSizeY());
				Brush->DrawAs = ESlateBrushDrawType::Image;
				GBrushes.Add(Brush);
			}
		}
	}

	static float Elapsed(double Since)
	{
		return static_cast<float>(FPlatformTime::Seconds() - Since);
	}

	class SBRLoadingScreen : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SBRLoadingScreen) {}
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs)
		{
			Seed = GState.Seed;
			StartTime = GState.MapStart > 0.0 ? GState.MapStart : FPlatformTime::Seconds();
			Shown = GState.Phase == 0 ? 0.f : GState.Progress;
			FSlateFontInfo TitleFont = FCoreStyle::GetDefaultFontStyle("Bold", 72);
			TitleFont.LetterSpacing = 420;
			FSlateFontInfo SubFont = FCoreStyle::GetDefaultFontStyle("Regular", 18);
			SubFont.LetterSpacing = 600;
			const FSlateFontInfo StatusFont = FCoreStyle::GetDefaultFontStyle("Bold", 17);
			const FSlateFontInfo TipFont = FCoreStyle::GetDefaultFontStyle("Italic", 16);
			const FSlateFontInfo PctFont = FCoreStyle::GetDefaultFontStyle("Bold", 26);
			const FLinearColor Gold(1.f, 0.78f, 0.28f);

			ChildSlot
			[
				SNew(SOverlay)
				+ SOverlay::Slot()
				[
					SNew(SBorder)
					.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
					.BorderBackgroundColor(FLinearColor(0.02f, 0.03f, 0.05f))
				]
				+ SOverlay::Slot()
				[
					MakeBackground(false)
				]
				+ SOverlay::Slot()
				[
					MakeBackground(true)
				]
				// Vignette at the bottom so the text reads on any image.
				+ SOverlay::Slot()
				.VAlign(VAlign_Bottom)
				[
					SNew(SBox)
					.HeightOverride(330.f)
					[
						SNew(SBorder)
						.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
						.BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.62f))
					]
				]
				+ SOverlay::Slot()
				.VAlign(VAlign_Top)
				.HAlign(HAlign_Left)
				.Padding(70.f, 60.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("WARGROUNDS")))
						.Font(TitleFont)
						.ColorAndOpacity(FLinearColor::White)
						.ShadowOffset(FVector2D(3.f, 3.f))
						.ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.7f))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(6.f, 2.f, 0.f, 0.f)
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("THE ISLAND AWAITS")))
						.Font(SubFont)
						.ColorAndOpacity(Gold)
						.ShadowOffset(FVector2D(2.f, 2.f))
						.ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.7f))
					]
				]
				+ SOverlay::Slot()
				.VAlign(VAlign_Bottom)
				.Padding(70.f, 0.f, 70.f, 56.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 22.f)
					[
						SNew(STextBlock)
						.Text(this, &SBRLoadingScreen::GetTip)
						.Font(TipFont)
						.ColorAndOpacity(FLinearColor(0.85f, 0.88f, 0.92f))
						.AutoWrapText(true)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 10.f)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 12.f, 0.f)
						[
							SNew(SCircularThrobber)
							.Radius(11.f)
						]
						+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
						[
							SNew(STextBlock)
							.Text(this, &SBRLoadingScreen::GetStatus)
							.Font(StatusFont)
							.ColorAndOpacity(FLinearColor::White)
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[
							SNew(STextBlock)
							.Text(this, &SBRLoadingScreen::GetPercentText)
							.Font(PctFont)
							.ColorAndOpacity(Gold)
						]
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SBox)
						.HeightOverride(10.f)
						[
							SNew(SProgressBar)
							.Percent(this, &SBRLoadingScreen::GetPercent)
							.FillColorAndOpacity(Gold)
							.BackgroundImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
							.FillImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
							.BorderPadding(FVector2D::ZeroVector)
						]
					]
				]
			];
		}

		virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override
		{
			SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
			// Map loading gives no real progress, so ease towards the expected load time; streaming is measured.
			float Target = GState.Progress;
			if (GState.Phase == 0)
			{
				const float T = Elapsed(GState.MapStart) / FMath::Max(1.f, GState.ExpectedLoad);
				Target = 0.72f * (1.f - FMath::Exp(-2.2f * T));
			}
			Shown = FMath::Max(Shown, FMath::FInterpTo(Shown, Target, InDeltaTime, 4.f));
		}

	private:
		TSharedRef<SWidget> MakeBackground(bool bTop)
		{
			return SNew(SScaleBox)
				.Stretch(EStretch::ScaleToFill)
				[
					SNew(SImage)
					.Image(this, bTop ? &SBRLoadingScreen::GetTopBrush : &SBRLoadingScreen::GetBottomBrush)
					.ColorAndOpacity(this, bTop ? &SBRLoadingScreen::GetTopColor : &SBRLoadingScreen::GetBottomColor)
					.RenderTransformPivot(FVector2D(0.5f, 0.5f))
					.RenderTransform(this, bTop ? &SBRLoadingScreen::GetTopTransform : &SBRLoadingScreen::GetBottomTransform)
				];
		}

		static constexpr float SlideTime = 7.f;
		static constexpr float FadeTime = 1.4f;

		float SlideClock() const { return static_cast<float>(FPlatformTime::Seconds() - StartTime); }
		int32 SlideIndex(int32 Offset) const
		{
			const int32 N = GBrushes.Num();
			if (N == 0)
			{
				return INDEX_NONE;
			}
			const int32 I = FMath::FloorToInt(SlideClock() / SlideTime) + Offset + Seed;
			return ((I % N) + N) % N;
		}
		const FSlateBrush* GetTopBrush() const { const int32 I = SlideIndex(0); return I != INDEX_NONE ? GBrushes[I].Get() : FCoreStyle::Get().GetBrush("NoBrush"); }
		const FSlateBrush* GetBottomBrush() const { const int32 I = SlideIndex(-1); return I != INDEX_NONE ? GBrushes[I].Get() : FCoreStyle::Get().GetBrush("NoBrush"); }
		FSlateColor GetTopColor() const
		{
			const float Local = FMath::Fmod(SlideClock(), SlideTime);
			return FLinearColor(1.f, 1.f, 1.f, FMath::Clamp(Local / FadeTime, 0.f, 1.f));
		}
		FSlateColor GetBottomColor() const { return FLinearColor::White; }
		TOptional<FSlateRenderTransform> ZoomFor(float LocalTime) const
		{
			// Slow push-in on every slide.
			return FSlateRenderTransform(1.04f + 0.06f * FMath::Clamp(LocalTime / (SlideTime + FadeTime), 0.f, 1.f));
		}
		TOptional<FSlateRenderTransform> GetTopTransform() const { return ZoomFor(FMath::Fmod(SlideClock(), SlideTime)); }
		TOptional<FSlateRenderTransform> GetBottomTransform() const { return ZoomFor(FMath::Fmod(SlideClock(), SlideTime) + SlideTime); }

		FText GetTip() const
		{
			const int32 I = (FMath::FloorToInt(SlideClock() / 6.f) + Seed) % UE_ARRAY_COUNT(Tips);
			return FText::FromString(FString(TEXT("TIP  ")) + Tips[I]);
		}
		TOptional<float> GetPercent() const { return Shown; }
		FText GetPercentText() const { return FText::FromString(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Shown * 100.f))); }
		FText GetStatus() const
		{
			if (GState.Phase == 0)
			{
				const float T = Elapsed(GState.MapStart);
				if (T < 4.f)
				{
					return FText::FromString(TEXT("Loading the island..."));
				}
				return FText::FromString(T < GState.ExpectedLoad * 0.6f ? TEXT("Loading terrain, towns and props...") : TEXT("Loading characters, vehicles and weapons..."));
			}
			if (GState.Phase == 2 || Shown >= 0.995f)
			{
				return FText::FromString(TEXT("Ready. Dropping in!"));
			}
			if (GState.Preload < 1.f)
			{
				return FText::FromString(FString::Printf(TEXT("Loading gear and weapons (%d%%)"), FMath::RoundToInt(GState.Preload * 100.f)));
			}
			if (GState.Shaders > 0)
			{
				return FText::FromString(FString::Printf(TEXT("Preparing shaders (%d left)"), GState.Shaders));
			}
			if (GState.Wanting > 0)
			{
				return FText::FromString(FString::Printf(TEXT("Streaming high-res textures (%d left)"), GState.Wanting));
			}
			return FText::FromString(TEXT("Finishing up..."));
		}

		double StartTime = FPlatformTime::Seconds();
		int32 Seed = 0;
		float Shown = 0.f;
	};

	static int32 RemainingShaders()
	{
		int32 Jobs = FShaderPipelineCache::NumPrecompilesRemaining();
#if WITH_EDITOR
		if (GShaderCompilingManager)
		{
			Jobs += GShaderCompilingManager->GetNumRemainingJobs();
		}
#endif
		return Jobs;
	}

	static void RemoveOverlay()
	{
		if (GOverlay.IsValid() && GEngine && GEngine->GameViewport)
		{
			GEngine->GameViewport->RemoveViewportWidgetContent(GOverlay.ToSharedRef());
		}
		GOverlay.Reset();
		if (GTicker.IsValid())
		{
			FTSTicker::GetCoreTicker().RemoveTicker(GTicker);
			GTicker.Reset();
		}
	}

	static bool TickStreaming(float DeltaTime)
	{
		if (!GEngine || !GEngine->GameViewport)
		{
			return true;
		}
		if (!GOverlay.IsValid())
		{
			GOverlay = SNew(SBRLoadingScreen);
			GEngine->GameViewport->AddViewportWidgetContent(GOverlay.ToSharedRef(), 10000);
		}

		const float T = Elapsed(GState.StreamStart);
		if (GState.Phase == 2)
		{
			const float A = 1.f - Elapsed(GState.FadeStart) / 0.6f;
			GOverlay->SetRenderOpacity(FMath::Clamp(A, 0.f, 1.f));
			if (A <= 0.f)
			{
				RemoveOverlay();
				return false;
			}
			return true;
		}

		GState.Wanting = IStreamingManager::Get().GetNumWantingResources();
		GState.Shaders = RemainingShaders();
		GState.Preload = BRPerf::GetPreloadProgress();
		GState.MaxWanting = FMath::Max(GState.MaxWanting, (float)GState.Wanting);
		GState.MaxShaders = FMath::Max(GState.MaxShaders, (float)GState.Shaders);
		const float Streamed = 1.f - GState.Wanting / GState.MaxWanting;
		const float Compiled = 1.f - GState.Shaders / GState.MaxShaders;
		const float Settle = FMath::Clamp(T / CVarBRLoadingMin.GetValueOnGameThread(), 0.f, 1.f);
		const float Work = (Streamed + Compiled + GState.Preload + Settle) / 4.f;
		GState.Progress = FMath::Max(GState.Progress, 0.72f + 0.28f * Work);

		const bool bDone = GState.Wanting == 0 && GState.Shaders == 0 && GState.Preload >= 1.f && !IsAsyncLoading();
		if ((bDone && T >= CVarBRLoadingMin.GetValueOnGameThread()) || T > CVarBRLoadingMax.GetValueOnGameThread())
		{
			GState.Progress = 1.f;
			GState.Phase = 2;
			GState.FadeStart = FPlatformTime::Seconds() + 0.4;
			UE_LOG(LogTemp, Display, TEXT("BRLoading: streaming done in %.1fs (wanting=%d shaders=%d)"), T, GState.Wanting, GState.Shaders);
		}
		return true;
	}

	static void OnPreLoadMap(const FString& MapName)
	{
		if (IsRunningDedicatedServer())
		{
			return;
		}
		RemoveOverlay();
		LoadTextures();
		GState = FState();
		GState.MapName = MapName;
		GState.Seed = FMath::Rand() % 64;
		GState.MapStart = FPlatformTime::Seconds();
		FString Saved;
		if (FFileHelper::LoadFileToString(Saved, *SavePath()))
		{
			GState.ExpectedLoad = FMath::Clamp(FCString::Atof(*Saved), 3.f, 300.f);
		}

		if (IsMoviePlayerEnabled() && GetMoviePlayer())
		{
			FLoadingScreenAttributes Attributes;
			Attributes.bAutoCompleteWhenLoadingCompletes = true;
			Attributes.bMoviesAreSkippable = false;
			Attributes.bWaitForManualStop = false;
			Attributes.MinimumLoadingScreenDisplayTime = 0.5f;
			Attributes.WidgetLoadingScreen = SNew(SBRLoadingScreen);
			GetMoviePlayer()->SetupLoadingScreen(Attributes);
		}
	}

	static void OnPostLoadMap(UWorld* World)
	{
		if (IsRunningDedicatedServer() || GState.MapStart <= 0.0)
		{
			return;
		}
		const float LoadTime = Elapsed(GState.MapStart);
		if (World)
		{
			FFileHelper::SaveStringToFile(FString::Printf(TEXT("%.2f"), LoadTime), *SavePath());
		}
		UE_LOG(LogTemp, Display, TEXT("BRLoading: map %s loaded in %.1fs"), *GState.MapName, LoadTime);

		GState.Phase = 1;
		GState.StreamStart = FPlatformTime::Seconds();
		GState.Progress = 0.72f;
		if (!GTicker.IsValid())
		{
			GTicker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&TickStreaming), 0.f);
		}
	}

	void ShowNow()
	{
		if (IsRunningDedicatedServer() || !GEngine || !GEngine->GameViewport)
		{
			return;
		}
		OnPreLoadMap(FString());
		GOverlay = SNew(SBRLoadingScreen);
		GEngine->GameViewport->AddViewportWidgetContent(GOverlay.ToSharedRef(), 10000);
	}

	void Startup()
	{
		GPreLoadHandle = FCoreUObjectDelegates::PreLoadMap.AddStatic(&OnPreLoadMap);
		GPostLoadHandle = FCoreUObjectDelegates::PostLoadMapWithWorld.AddStatic(&OnPostLoadMap);
	}

	void Shutdown()
	{
		FCoreUObjectDelegates::PreLoadMap.Remove(GPreLoadHandle);
		FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(GPostLoadHandle);
		if (GTicker.IsValid())
		{
			FTSTicker::GetCoreTicker().RemoveTicker(GTicker);
			GTicker.Reset();
		}
		GOverlay.Reset();
		GBrushes.Reset();
		GTextures.Reset();
	}

	static void TestOverlay(const TArray<FString>& Args)
	{
		GState = FState();
		GState.MapStart = FPlatformTime::Seconds() - 1.0;
		LoadTextures();
		OnPostLoadMap(nullptr);
		if (Args.Num() > 0)
		{
			IConsoleManager::Get().FindConsoleVariable(TEXT("BR.LoadingMinTime"))->Set(FCString::Atof(*Args[0]));
		}
	}

	static FAutoConsoleCommand TestCmd(TEXT("BR.LoadingScreen"), TEXT("BR.LoadingScreen [minSeconds]: shows the streaming loading screen now."), FConsoleCommandWithArgsDelegate::CreateStatic(&TestOverlay));
}
