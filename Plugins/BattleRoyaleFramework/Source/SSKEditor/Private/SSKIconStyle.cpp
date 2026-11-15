// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#include "SSKIconStyle.h"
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

TSharedPtr<FSlateStyleSet> FSSKIconStyle::StyleInstance = nullptr;

void FSSKIconStyle::Initialize()
{
	if (!StyleInstance.IsValid())
	{
		StyleInstance = Create();
		FSlateStyleRegistry::RegisterSlateStyle(*StyleInstance);
	}
}

void FSSKIconStyle::Shutdown()
{
	FSlateStyleRegistry::UnRegisterSlateStyle(*StyleInstance);
	ensure(StyleInstance.IsUnique());
	StyleInstance.Reset();
}

FName FSSKIconStyle::GetStyleSetName()
{
	static FName StyleSetName(TEXT("SSKStyle"));
	return StyleSetName;
}


const FVector2D Icon16x16(16.0f, 16.0f);
const FVector2D Icon20x20(20.0f, 20.0f);
const FVector2D Icon40x40(40.0f, 40.0f);

TSharedRef< FSlateStyleSet > FSSKIconStyle::Create()
{
	TSharedRef< FSlateStyleSet > Style = MakeShareable(new FSlateStyleSet("SSKStyle"));
	TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("SteamSubsystemKit"));
	FString ResourcesPath;
	
	if (Plugin.IsValid())
	{
		ResourcesPath = Plugin->GetBaseDir() / TEXT("Resources");
		Style->SetContentRoot(ResourcesPath);
	}
	else
	{
		// Fallback to module directory if plugin not found
		ResourcesPath = FPaths::ProjectPluginsDir() / TEXT("SteamSubsystemKit") / TEXT("Resources");
		Style->SetContentRoot(ResourcesPath);
	}

	// Check if nav bar icon file exists, use it for toolbar; otherwise fallback to Icon128.png
	FString NavBarIconPath = ResourcesPath / TEXT("SSK Nav Bar.png");
	if (FPaths::FileExists(NavBarIconPath))
	{
		// Use SSK Nav Bar.png for the toolbar icon
		Style->Set("SSK.PluginAction", new IMAGE_BRUSH(TEXT("SSK Nav Bar"), Icon20x20));
		UE_LOG(LogTemp, Log, TEXT("Using 'SSK Nav Bar.png' for SSK toolbar icon"));
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("SSK Nav Bar icon not found at: %s"), *NavBarIconPath);
		UE_LOG(LogTemp, Warning, TEXT("Falling back to Icon128.png"));
		// Fallback to Icon128.png if Nav Bar icon doesn't exist
		FString FallbackIconPath = ResourcesPath / TEXT("Icon128.png");
		if (FPaths::FileExists(FallbackIconPath))
		{
			Style->Set("SSK.PluginAction", new IMAGE_BRUSH(TEXT("Icon128"), Icon20x20));
			UE_LOG(LogTemp, Log, TEXT("Using fallback Icon128.png for SSK toolbar icon"));
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("Neither 'SSK Nav Bar.png' nor 'Icon128.png' found in Resources folder!"));
		}
	}
	return Style;
}

void FSSKIconStyle::ReloadTextures()
{
	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().GetRenderer()->ReloadTextureResources();
	}
}

const ISlateStyle& FSSKIconStyle::Get()
{
	return *StyleInstance;
}

