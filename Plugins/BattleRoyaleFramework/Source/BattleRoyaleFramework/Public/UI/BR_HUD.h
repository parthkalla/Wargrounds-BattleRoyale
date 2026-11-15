#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "Shared/BR_Types.h"
#include "GameFramework/HUD.h"
#include "BR_HUD.generated.h"

class UFont;

class ABR_IntroCinematic;
class UBR_MatchFlowComponent;
class UTexture2D;

USTRUCT(BlueprintType)
struct FBR_MapArea
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|HUD|Map")
	FString Name;

	/** World XY of the label centre. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|HUD|Map")
	FVector2D Location = FVector2D::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|HUD|Map")
	bool bMajor = true;
};

UCLASS(Blueprintable)
class BATTLEROYALEFRAMEWORK_API ABR_HUD : public AHUD
{
	GENERATED_BODY()

public:
	ABR_HUD();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void DrawHUD() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION(BlueprintImplementableEvent, Category = "BattleRoyale|HUD")
	void OnMatchHudRefresh();

	UFUNCTION(BlueprintCallable, Exec, Category = "BattleRoyale|HUD")
	void ToggleMap();

	/** PUBG-style inventory screen (Tab). */
	UFUNCTION(BlueprintCallable, Exec, Category = "BattleRoyale|HUD")
	void ToggleInventory();

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|HUD")
	bool IsInventoryOpen() const { return bInventoryOpen; }

	/** Places the map marker at world XY. */
	UFUNCTION(BlueprintCallable, Exec, Category = "BattleRoyale|HUD|Map")
	void BRMark(float X, float Y);

	/** Places the map marker this many meters in front of the player. */
	UFUNCTION(BlueprintCallable, Exec, Category = "BattleRoyale|HUD|Map")
	void BRMarkAhead(float Meters);

	UFUNCTION(BlueprintCallable, Exec, Category = "BattleRoyale|HUD|Map")
	void BRMarkClear();

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|HUD|Map")
	bool HasMarker() const { return bHasMarker; }

	/** Canvas overlay for lobby / plane / skydive prompts and timers. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BattleRoyale|HUD")
	bool bDrawMatchCanvasHud = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BattleRoyale|HUD")
	TSubclassOf<ABR_IntroCinematic> IntroCinematicClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BattleRoyale|HUD|Map")
	TSoftObjectPtr<UTexture2D> MapTexture;

	/** World XY of the map texture's top-left corner (texture U = world X, V = world Y). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BattleRoyale|HUD|Map")
	FVector2D MapWorldMin = FVector2D(-232000.0, -212000.0);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BattleRoyale|HUD|Map")
	float MapWorldSize = 440000.0f;

	/** World width shown by the corner minimap. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BattleRoyale|HUD|Map")
	float MinimapWorldSpan = 60000.0f;

	/** The full map pops up for this long when the plane takes off so the route is visible. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BattleRoyale|HUD|Map")
	float AutoMapOnPlaneSeconds = 5.0f;

	/** Named locations drawn on the full map and minimap. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BattleRoyale|HUD|Map")
	TArray<FBR_MapArea> MapAreas;

protected:
	void DrawAreaLabels(const FVector2D& UV0, float SpanUV, float X0, float Y0, float Size, float Scale);
	void DrawWeaponHud(const APawn* Pawn);
	void DrawAircraftHud(const APawn* Pawn);
	void DrawInventory(const APawn* Pawn);
	void DrawSurvivalHud(const APawn* Pawn);
	void DrawThrowableHud(const APawn* Pawn);
	void DrawTeamList();
	void DrawTopRightStats();
	void DrawKillFeed();

	UFUNCTION()
	void HandleKillFeed(FBR_KillEvent KillEvent);

	struct FBRFeedLine
	{
		FString Killer;
		FString Victim;
		FString Weapon;
		bool bHeadshot = false;
		bool bMine = false;
		float Time = 0.f;
	};
	TArray<FBRFeedLine> KillFeed;
	FString LastKillNotice;
	float LastKillNoticeTime = -100.f;
	bool bKillFeedBound = false;
	/** Eliminated: who is being watched, plus previous / next / exit match buttons. */
	void DrawSpectatorHud(const APawn* Target);
	bool DrawButton(int32 Index, const FString& Label, float X, float Y, float W, float H, const FLinearColor& Accent);
	void OnArrowLeft();
	void OnArrowRight();
	void SpectateStep(bool bForward);
	void ExitMatch();
	/** Draws a texture icon; returns false (and draws nothing) if the texture is missing. */
	bool DrawIcon(const FSoftObjectPath& Path, float X, float Y, float W, float H, const FLinearColor& Tint = FLinearColor::White);
	/** True when the nearest focused pickup is an item rather than a gun. */
	bool IsItemFocusPreferred(const APawn* Pawn) const;
	static UFont* HudFontObject();
	static FSlateFontInfo HudFont(float Scale);
	FVector2D MeasureText(const FString& Text, float Scale) const;
	void DrawCenteredText(const FString& Text, float Y, float Scale, const FLinearColor& Color);
	void DrawTextAt(const FString& Text, float X, float Y, float Scale, const FLinearColor& Color);
	void DrawRect(const FLinearColor& Color, float X, float Y, float W, float H);
	void DrawLobby(const UBR_MatchFlowComponent* Flow);
	void DrawIntroOverlay();
	void DrawFullMap(const UBR_MatchFlowComponent* Flow);
	void DrawMinimap(const UBR_MatchFlowComponent* Flow);
	void DrawMarker(const FVector2D& At, float Yaw, float Size, const FLinearColor& Color);
	FVector2D WorldToMapUV(const FVector& World) const;
	bool GetViewerLocation(FVector& OutLoc, float& OutYaw) const;
	void UpdateIntro(const UBR_MatchFlowComponent* Flow);
	void HandleMapClick();
	void UpdateMapCursor();
	void DrawPin(const FVector2D& Tip, float Size, const FLinearColor& Color);
	void DrawWorldMarker();
	void DrawCompass(float Yaw);
	float GetMarkerDistance() const;
	static FString FormatDistance(float Cm);
	/** Blue zone tint, blue zone edge and white safe circle on a map view showing UV0 .. UV0 + Span. */
	void DrawZoneOnMap(const FVector2D& UV0, float Span, float X0, float Y0, float Size, bool bMini);
	/** PUBG-style zone timer bar under the minimap; returns its height. */
	float DrawZoneTimer(float X, float Y, float W);
	void DrawZoneAnnouncement();
	void DrawClippedLine(FVector2D A, FVector2D B, const FBox2D& Clip, const FLinearColor& Color, float Thickness);
	void DrawDashedLine(const FVector2D& A, const FVector2D& B, const FBox2D& Clip, float Dash, float Gap, const FLinearColor& Color, float Thickness);
	void OnMapZoomIn() { ZoomMap(1); }
	void OnMapZoomOut() { ZoomMap(-1); }
	void ZoomMap(int32 Steps);
	void OnMapMouseReleased();
	void SetMapInputActive(bool bActive);

	TWeakObjectPtr<ABR_IntroCinematic> Intro;

	bool bHasMarker = false;
	FVector MarkerLocation = FVector::ZeroVector;
	/** Last drawn full-map rect: X, Y, Size. */
	FVector FullMapRect = FVector::ZeroVector;
	bool bMapCursorActive = false;

	/** Full map zoom (1 = whole island) and the map UV at the centre of the view. */
	float MapZoom = 1.0f;
	FVector2D MapViewCenter = FVector2D(0.5, 0.5);
	/** Texture UV window of the last drawn full map. */
	FVector2D FullMapUV0 = FVector2D::ZeroVector;
	float FullMapSpan = 1.0f;
	bool bMapMouseDown = false;
	bool bMapDragging = false;
	FVector2D MapDragStartMouse = FVector2D::ZeroVector;
	FVector2D MapDragStartCenter = FVector2D::ZeroVector;

	/** Zone phase announcement shown in the middle of the screen. */
	int32 LastZoneKey = -1;
	float ZoneAnnounceUntil = 0.0f;
	FString ZoneAnnounceText;

	UPROPERTY(Transient)
	TObjectPtr<UInputComponent> HudInput;

	/** Pushed only while the map is open so the mouse wheel zooms the map instead of switching weapons. */
	UPROPERTY(Transient)
	TObjectPtr<UInputComponent> MapInput;
	bool bMapInputPushed = false;

	UPROPERTY(Transient)
	TMap<FName, TObjectPtr<UTexture2D>> IconCache;

	bool bIntroPlayed = false;
	bool bMapOpen = false;
	bool bInventoryOpen = false;
	bool bInventoryDragging = false;
	int32 InventoryDragItem = INDEX_NONE;
	float PlanePhaseStartTime = -1.0f;

	/** The HUD is showing another player's stats: hide prompts that only make sense for the local pawn. */
	bool bSpectatorView = false;
	bool bSpectating = false;
	/** Spectator buttons as X, Y, W, H: previous, next, exit match. */
	FVector4f SpectateButtons[3];
};
