// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#include "EMLIconStyle.h"
#include "Framework/Application/SlateApplication.h"
#include "Styling/SlateStyleRegistry.h"
#include "Slate/SlateGameResources.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/Paths.h"

#define RootToContentDir Style->RootToContentDir

#if ENGINE_MAJOR_VERSION == 4
#define IMAGE_BRUSH( RelativePath, ... ) FSlateImageBrush( FPaths::ProjectContentDir() / "UI" / RelativePath + TEXT(".png"), __VA_ARGS__)
#else
#include "Styling/SlateStyleMacros.h"
#endif

TSharedPtr<FSlateStyleSet> FEMLIconStyle::StyleInstance = nullptr;

void FEMLIconStyle::Initialize()
{
	if (!StyleInstance.IsValid())
	{
		StyleInstance = Create();
		FSlateStyleRegistry::RegisterSlateStyle(*StyleInstance);
	}
}

void FEMLIconStyle::Shutdown()
{
	FSlateStyleRegistry::UnRegisterSlateStyle(*StyleInstance);
	ensure(StyleInstance.IsUnique());
	StyleInstance.Reset();
}

FName FEMLIconStyle::GetStyleSetName()
{
	static FName StyleSetName(TEXT("EMLStyle"));
	return StyleSetName;
}


const FVector2D Icon16x16(16.0f, 16.0f);
const FVector2D Icon20x20(20.0f, 20.0f);
const FVector2D Icon40x40(40.0f, 40.0f);

TSharedRef< FSlateStyleSet > FEMLIconStyle::Create()
{
	TSharedRef< FSlateStyleSet > Style = MakeShareable(new FSlateStyleSet("EMLStyle"));
	TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("ExtremeMultiplayerLobby"));
	FString ResourcesPath;
	
	if (Plugin.IsValid())
	{
		ResourcesPath = Plugin->GetBaseDir() / TEXT("Resources");
		Style->SetContentRoot(ResourcesPath);
	}
	else
	{
		// Fallback to module directory if plugin not found
		ResourcesPath = FPaths::ProjectPluginsDir() / TEXT("ExtremeMultiplayerLobby") / TEXT("Resources");
		Style->SetContentRoot(ResourcesPath);
	}

	// Use Logo.png for the toolbar icon
	FString LogoIconPath = ResourcesPath / TEXT("Logo.png");
	if (FPaths::FileExists(LogoIconPath))
	{
		// Use Logo.png for the toolbar icon
		Style->Set("EML.PluginAction", new IMAGE_BRUSH(TEXT("Logo"), Icon20x20));
		UE_LOG(LogTemp, Log, TEXT("Using 'Logo.png' for EML toolbar icon"));
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("EML Logo icon not found at: %s"), *LogoIconPath);
		UE_LOG(LogTemp, Warning, TEXT("Falling back to Icon128.png"));
		// Fallback to Icon128.png if Logo doesn't exist
		FString FallbackIconPath = ResourcesPath / TEXT("Icon128.png");
		if (FPaths::FileExists(FallbackIconPath))
		{
			Style->Set("EML.PluginAction", new IMAGE_BRUSH(TEXT("Icon128"), Icon20x20));
			UE_LOG(LogTemp, Log, TEXT("Using fallback Icon128.png for EML toolbar icon"));
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("Neither 'Logo.png' nor 'Icon128.png' found in Resources folder!"));
		}
	}
	return Style;
}

void FEMLIconStyle::ReloadTextures()
{
	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().GetRenderer()->ReloadTextureResources();
	}
}

const ISlateStyle& FEMLIconStyle::Get()
{
	return *StyleInstance;
}

