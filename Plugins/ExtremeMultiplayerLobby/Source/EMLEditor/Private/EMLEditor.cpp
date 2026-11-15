// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#include "EMLEditor.h"
#include "EMLIconStyle.h"
#include "ToolMenus.h"
#include "SlateCore.h"
#include "EditorStyle.h"
#include "EditorStyleSet.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Widgets/Notifications/SNotificationList.h"
#include "HAL/PlatformFilemanager.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/MessageDialog.h"

#define LOCTEXT_NAMESPACE "FEMLEditorModule"

DEFINE_LOG_CATEGORY(LogEMLEditor);

void FEMLEditorModule::StartupModule()
{
	FEMLIconStyle::Initialize();
	// Register a function to be called when the menu system is initialized
	// The callback will be invoked when the menu system is ready, regardless of plugin load order
	UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(
		this, &FEMLEditorModule::RegisterMenuExtensions));
}

void FEMLEditorModule::ShutdownModule()
{
	// Unregister the startup function
	UToolMenus::UnRegisterStartupCallback(this);

	// Unregister all our menu extensions
	UToolMenus::UnregisterOwner(this);
	
	FEMLIconStyle::Shutdown();
}

void FEMLEditorModule::RegisterMenuExtensions()
{
	// Use the current object as the owner of the menus
	FToolMenuOwnerScoped OwnerScoped(this);

	// Extend the "ModesToolBar" section of the main toolbar
#if ENGINE_MAJOR_VERSION == 5
	UToolMenu* ToolbarMenu = UToolMenus::Get()->ExtendMenu("LevelEditor.LevelEditorToolBar.PlayToolBar");
#else
	UToolMenu* ToolbarMenu = UToolMenus::Get()->ExtendMenu("LevelEditor.LevelEditorToolBar");
#endif
	if (!ToolbarMenu)
	{
		UE_LOG(LogEMLEditor, Warning, TEXT("ToolbarMenu not found!"));
		return;
	}
	FToolMenuSection& ToolbarSection = ToolbarMenu->FindOrAddSection("File");

	FUIAction ComboButtonAction;
	ComboButtonAction.ExecuteAction = FExecuteAction::CreateLambda([] {});
	// Insert after File section - independent of other plugins
	FToolMenuSection& Section = ToolbarMenu->AddSection("EMLSection", LOCTEXT("EMLSection", "Extreme Multiplayer Lobby"), FToolMenuInsert("File", EToolMenuInsertType::After));
	auto ComboButton = FToolMenuEntry::InitComboButton(
		"EMLCustomDropdownName",
		ComboButtonAction,
		FOnGetContent::CreateRaw(this, &FEMLEditorModule::GenerateMenuContent),
		LOCTEXT("EMLCustomDropdown", "Extreme Multiplayer Lobby"),
		LOCTEXT("EMLCustomDropdown_Tooltip", "Extreme Multiplayer Lobby Configuration Menu"),
#if ENGINE_MAJOR_VERSION == 5
		FSlateIcon(FEMLIconStyle::GetStyleSetName(), "EML.PluginAction"),
#else
		FSlateIcon(FEMLIconStyle::GetStyleSetName(), "EML.PluginAction"),
#endif
		false,
		"EMLCustomDropdownName"
	);
#if ENGINE_MAJOR_VERSION == 5
	ComboButton.StyleNameOverride = "CalloutToolbar";
#endif
	Section.AddEntry(ComboButton);
}

void FEMLEditorModule::ConfigureWithSteam()
{
	if (ConfigureDefaultEngineIniForSteam())
	{
		FNotificationInfo Info(LOCTEXT("EMLSteamConfigured", "EML configured for Steam successfully! Please restart the editor for changes to take effect."));
		Info.bFireAndForget = true;
		Info.ExpireDuration = 5.0f;
		Info.bUseLargeFont = false;
		FSlateNotificationManager::Get().AddNotification(Info);
		UE_LOG(LogEMLEditor, Log, TEXT("EML configured for Steam successfully"));
	}
	else
	{
		FNotificationInfo Info(LOCTEXT("EMLSteamConfigFailed", "Failed to configure EML for Steam. Check the Output Log for details."));
		Info.bFireAndForget = true;
		Info.ExpireDuration = 5.0f;
		Info.bUseLargeFont = false;
		FSlateNotificationManager::Get().AddNotification(Info);
		UE_LOG(LogEMLEditor, Error, TEXT("Failed to configure EML for Steam"));
	}
}

void FEMLEditorModule::ConfigureWithEOS()
{
	if (ConfigureDefaultEngineIniForEOS())
	{
		FNotificationInfo Info(LOCTEXT("EMLEOSConfigured", "EML configured for EOS successfully! Please restart the editor for changes to take effect."));
		Info.bFireAndForget = true;
		Info.ExpireDuration = 5.0f;
		Info.bUseLargeFont = false;
		FSlateNotificationManager::Get().AddNotification(Info);
		UE_LOG(LogEMLEditor, Log, TEXT("EML configured for EOS successfully"));
	}
	else
	{
		FNotificationInfo Info(LOCTEXT("EMLEOSConfigFailed", "Failed to configure EML for EOS. Check the Output Log for details."));
		Info.bFireAndForget = true;
		Info.ExpireDuration = 5.0f;
		Info.bUseLargeFont = false;
		FSlateNotificationManager::Get().AddNotification(Info);
		UE_LOG(LogEMLEditor, Error, TEXT("Failed to configure EML for EOS"));
	}
}

TSharedRef<SWidget> FEMLEditorModule::GenerateMenuContent()
{
	FMenuBuilder MenuBuilder(true, nullptr);

	MenuBuilder.BeginSection(NAME_None, LOCTEXT("ConfigurationHeader", "CONFIGURATION"));
	
	MenuBuilder.AddMenuEntry(
		LOCTEXT("ConfigureWithSteam", "Configure with Steam"),
		LOCTEXT("ConfigureWithSteam_Tooltip", "Configure EML to use Steam as the online subsystem"),
#if ENGINE_MAJOR_VERSION == 5
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Networking"),
#else
		FSlateIcon(FEditorStyle::GetStyleSetName(), "Icons.Networking"),
#endif
		FUIAction(FExecuteAction::CreateRaw(this, &FEMLEditorModule::ConfigureWithSteam))
	);

	MenuBuilder.AddMenuEntry(
		LOCTEXT("ConfigureWithEOS", "Configure with EOS"),
		LOCTEXT("ConfigureWithEOS_Tooltip", "Configure EML to use EOS (Epic Online Services) as the online subsystem"),
#if ENGINE_MAJOR_VERSION == 5
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Networking"),
#else
		FSlateIcon(FEditorStyle::GetStyleSetName(), "Icons.Networking"),
#endif
		FUIAction(FExecuteAction::CreateRaw(this, &FEMLEditorModule::ConfigureWithEOS))
	);

	MenuBuilder.EndSection();

	return MenuBuilder.MakeWidget();
}

FString FEMLEditorModule::GetDefaultEngineIniPath()
{
	return FPaths::ProjectConfigDir() / TEXT("DefaultEngine.ini");
}

bool FEMLEditorModule::ConfigureDefaultEngineIniForSteam()
{
	FString EngineIniPath = GetDefaultEngineIniPath();
	FString EngineIniText;
	
	if (!FFileHelper::LoadFileToString(EngineIniText, *EngineIniPath))
	{
		UE_LOG(LogEMLEditor, Error, TEXT("Failed to read DefaultEngine.ini from: %s"), *EngineIniPath);
		return false;
	}

	bool bConfigChanged = false;

	// Configure [OnlineSubsystem] section
	FString OnlineSubsystemSection = TEXT("[OnlineSubsystem]");
	if (EngineIniText.Contains(OnlineSubsystemSection))
	{
		int32 SectionStart = EngineIniText.Find(OnlineSubsystemSection);
		int32 SectionEnd = EngineIniText.Find(TEXT("\n["), ESearchCase::IgnoreCase, ESearchDir::FromStart, SectionStart + 1);
		if (SectionEnd == INDEX_NONE)
		{
			SectionEnd = EngineIniText.Len();
		}

		FString OnlineSubsystemContent = EngineIniText.Mid(SectionStart, SectionEnd - SectionStart);
		
		// Update DefaultPlatformService to Steam
		int32 DefaultPlatformServiceIndex = OnlineSubsystemContent.Find(TEXT("DefaultPlatformService="));
		if (DefaultPlatformServiceIndex != INDEX_NONE)
		{
			int32 LineEndIndex = OnlineSubsystemContent.Find(TEXT("\n"), ESearchCase::IgnoreCase, ESearchDir::FromStart, DefaultPlatformServiceIndex);
			if (LineEndIndex == INDEX_NONE)
			{
				LineEndIndex = OnlineSubsystemContent.Len();
			}
			FString ExistingLine = OnlineSubsystemContent.Mid(DefaultPlatformServiceIndex, LineEndIndex - DefaultPlatformServiceIndex);
			if (!ExistingLine.Contains(TEXT("DefaultPlatformService=Steam")))
			{
				OnlineSubsystemContent.ReplaceInline(*ExistingLine, TEXT("DefaultPlatformService=Steam"));
				EngineIniText.ReplaceInline(*EngineIniText.Mid(SectionStart, SectionEnd - SectionStart), *OnlineSubsystemContent);
				bConfigChanged = true;
			}
		}
		else
		{
			OnlineSubsystemContent += TEXT("\nDefaultPlatformService=Steam");
			EngineIniText.ReplaceInline(*EngineIniText.Mid(SectionStart, SectionEnd - SectionStart), *OnlineSubsystemContent);
			bConfigChanged = true;
		}
	}
	else
	{
		EngineIniText += TEXT("\n[OnlineSubsystem]\nDefaultPlatformService=Steam\n");
		bConfigChanged = true;
	}

	// Configure [OnlineSubsystemSteam] section
	FString SteamSection = TEXT("[OnlineSubsystemSteam]");
	if (!EngineIniText.Contains(SteamSection))
	{
		EngineIniText += TEXT("\n[OnlineSubsystemSteam]\nbEnabled=True\n");
		bConfigChanged = true;
	}
	else
	{
		// Ensure bEnabled is set
		if (!EngineIniText.Contains(TEXT("[OnlineSubsystemSteam]") + FString(TEXT("\n")) + TEXT("bEnabled=True")))
		{
			int32 SteamSectionStart = EngineIniText.Find(SteamSection);
			int32 SteamSectionEnd = EngineIniText.Find(TEXT("\n["), ESearchCase::IgnoreCase, ESearchDir::FromStart, SteamSectionStart + 1);
			if (SteamSectionEnd == INDEX_NONE)
			{
				SteamSectionEnd = EngineIniText.Len();
			}
			FString SteamSectionContent = EngineIniText.Mid(SteamSectionStart, SteamSectionEnd - SteamSectionStart);
			if (!SteamSectionContent.Contains(TEXT("bEnabled=True")))
			{
				SteamSectionContent += TEXT("\nbEnabled=True");
				EngineIniText.ReplaceInline(*EngineIniText.Mid(SteamSectionStart, SteamSectionEnd - SteamSectionStart), *SteamSectionContent);
				bConfigChanged = true;
			}
		}
	}

	// Disable EOS if it exists
	FString EOSSection = TEXT("[OnlineSubsystemEOK]");
	if (EngineIniText.Contains(EOSSection))
	{
		int32 EOSSectionStart = EngineIniText.Find(EOSSection);
		int32 EOSSectionEnd = EngineIniText.Find(TEXT("\n["), ESearchCase::IgnoreCase, ESearchDir::FromStart, EOSSectionStart + 1);
		if (EOSSectionEnd == INDEX_NONE)
		{
			EOSSectionEnd = EngineIniText.Len();
		}
		FString EOSSectionContent = EngineIniText.Mid(EOSSectionStart, EOSSectionEnd - EOSSectionStart);
		if (!EOSSectionContent.Contains(TEXT("bEnabled=false")))
		{
			// Replace bEnabled=True with bEnabled=false or add it
			if (EOSSectionContent.Contains(TEXT("bEnabled=True")))
			{
				EOSSectionContent.ReplaceInline(TEXT("bEnabled=True"), TEXT("bEnabled=false"));
			}
			else
			{
				EOSSectionContent += TEXT("\nbEnabled=false");
			}
			EngineIniText.ReplaceInline(*EngineIniText.Mid(EOSSectionStart, EOSSectionEnd - EOSSectionStart), *EOSSectionContent);
			bConfigChanged = true;
		}
	}

	// Configure NetDriverDefinitions for Steam
	// UE 5.4 uses [/Script/Engine.GameEngine] (not Engine.Engine)
	FString EngineSection = TEXT("[/Script/Engine.GameEngine]");
	if (!EngineIniText.Contains(TEXT("+NetDriverDefinitions=(DefName=\"GameNetDriver\",DriverClassName=\"SteamSockets.SteamSocketsNetDriver\"")))
	{
		if (EngineIniText.Contains(EngineSection))
		{
			int32 EngineSectionStart = EngineIniText.Find(EngineSection);
			int32 EngineSectionEnd = EngineIniText.Find(TEXT("\n["), ESearchCase::IgnoreCase, ESearchDir::FromStart, EngineSectionStart + 1);
			if (EngineSectionEnd == INDEX_NONE)
			{
				EngineSectionEnd = EngineIniText.Len();
			}
			FString EngineSectionContent = EngineIniText.Mid(EngineSectionStart, EngineSectionEnd - EngineSectionStart);
			if (!EngineSectionContent.Contains(TEXT("NetDriverDefinitions")))
			{
				// UE 5.4 format: no /Script/ prefix for class paths
				EngineSectionContent += TEXT("\n!NetDriverDefinitions=ClearArray\n+NetDriverDefinitions=(DefName=\"GameNetDriver\",DriverClassName=\"SteamSockets.SteamSocketsNetDriver\",DriverClassNameFallback=\"OnlineSubsystemUtils.IpNetDriver\")\n");
				EngineIniText.ReplaceInline(*EngineIniText.Mid(EngineSectionStart, EngineSectionEnd - EngineSectionStart), *EngineSectionContent);
				bConfigChanged = true;
			}
		}
		else
		{
			// UE 5.4 format: use GameEngine section, no /Script/ prefix
			EngineIniText += TEXT("\n[/Script/Engine.GameEngine]\n!NetDriverDefinitions=ClearArray\n+NetDriverDefinitions=(DefName=\"GameNetDriver\",DriverClassName=\"SteamSockets.SteamSocketsNetDriver\",DriverClassNameFallback=\"OnlineSubsystemUtils.IpNetDriver\")\n");
			bConfigChanged = true;
		}
	}

	if (bConfigChanged)
	{
		if (!FFileHelper::SaveStringToFile(EngineIniText, *EngineIniPath))
		{
			UE_LOG(LogEMLEditor, Error, TEXT("Failed to write DefaultEngine.ini to: %s"), *EngineIniPath);
			return false;
		}
		UE_LOG(LogEMLEditor, Log, TEXT("Successfully configured DefaultEngine.ini for Steam"));
	}

	return true;
}

bool FEMLEditorModule::ConfigureDefaultEngineIniForEOS()
{
	FString EngineIniPath = GetDefaultEngineIniPath();
	FString EngineIniText;
	
	if (!FFileHelper::LoadFileToString(EngineIniText, *EngineIniPath))
	{
		UE_LOG(LogEMLEditor, Error, TEXT("Failed to read DefaultEngine.ini from: %s"), *EngineIniPath);
		return false;
	}

	bool bConfigChanged = false;

	// Configure [OnlineSubsystem] section
	FString OnlineSubsystemSection = TEXT("[OnlineSubsystem]");
	if (EngineIniText.Contains(OnlineSubsystemSection))
	{
		int32 SectionStart = EngineIniText.Find(OnlineSubsystemSection);
		int32 SectionEnd = EngineIniText.Find(TEXT("\n["), ESearchCase::IgnoreCase, ESearchDir::FromStart, SectionStart + 1);
		if (SectionEnd == INDEX_NONE)
		{
			SectionEnd = EngineIniText.Len();
		}

		FString OnlineSubsystemContent = EngineIniText.Mid(SectionStart, SectionEnd - SectionStart);
		
		// Update DefaultPlatformService to EOS (or EOK)
		int32 DefaultPlatformServiceIndex = OnlineSubsystemContent.Find(TEXT("DefaultPlatformService="));
		if (DefaultPlatformServiceIndex != INDEX_NONE)
		{
			int32 LineEndIndex = OnlineSubsystemContent.Find(TEXT("\n"), ESearchCase::IgnoreCase, ESearchDir::FromStart, DefaultPlatformServiceIndex);
			if (LineEndIndex == INDEX_NONE)
			{
				LineEndIndex = OnlineSubsystemContent.Len();
			}
			FString ExistingLine = OnlineSubsystemContent.Mid(DefaultPlatformServiceIndex, LineEndIndex - DefaultPlatformServiceIndex);
			if (!ExistingLine.Contains(TEXT("DefaultPlatformService=EOK")) && !ExistingLine.Contains(TEXT("DefaultPlatformService=EOS")))
			{
				OnlineSubsystemContent.ReplaceInline(*ExistingLine, TEXT("DefaultPlatformService=EOK"));
				EngineIniText.ReplaceInline(*EngineIniText.Mid(SectionStart, SectionEnd - SectionStart), *OnlineSubsystemContent);
				bConfigChanged = true;
			}
		}
		else
		{
			OnlineSubsystemContent += TEXT("\nDefaultPlatformService=EOK");
			EngineIniText.ReplaceInline(*EngineIniText.Mid(SectionStart, SectionEnd - SectionStart), *OnlineSubsystemContent);
			bConfigChanged = true;
		}
	}
	else
	{
		EngineIniText += TEXT("\n[OnlineSubsystem]\nDefaultPlatformService=EOK\n");
		bConfigChanged = true;
	}

	// Configure [OnlineSubsystemEOK] section
	FString EOSSection = TEXT("[OnlineSubsystemEOK]");
	if (!EngineIniText.Contains(EOSSection))
	{
		EngineIniText += TEXT("\n[OnlineSubsystemEOK]\nbEnabled=True\n");
		bConfigChanged = true;
	}
	else
	{
		// Ensure bEnabled is set to True
		int32 EOSSectionStart = EngineIniText.Find(EOSSection);
		int32 EOSSectionEnd = EngineIniText.Find(TEXT("\n["), ESearchCase::IgnoreCase, ESearchDir::FromStart, EOSSectionStart + 1);
		if (EOSSectionEnd == INDEX_NONE)
		{
			EOSSectionEnd = EngineIniText.Len();
		}
		FString EOSSectionContent = EngineIniText.Mid(EOSSectionStart, EOSSectionEnd - EOSSectionStart);
		if (!EOSSectionContent.Contains(TEXT("bEnabled=True")))
		{
			if (EOSSectionContent.Contains(TEXT("bEnabled=false")))
			{
				EOSSectionContent.ReplaceInline(TEXT("bEnabled=false"), TEXT("bEnabled=True"));
			}
			else
			{
				EOSSectionContent += TEXT("\nbEnabled=True");
			}
			EngineIniText.ReplaceInline(*EngineIniText.Mid(EOSSectionStart, EOSSectionEnd - EOSSectionStart), *EOSSectionContent);
			bConfigChanged = true;
		}
	}

	// Disable Steam if it exists
	FString SteamSection = TEXT("[OnlineSubsystemSteam]");
	if (EngineIniText.Contains(SteamSection))
	{
		int32 SteamSectionStart = EngineIniText.Find(SteamSection);
		int32 SteamSectionEnd = EngineIniText.Find(TEXT("\n["), ESearchCase::IgnoreCase, ESearchDir::FromStart, SteamSectionStart + 1);
		if (SteamSectionEnd == INDEX_NONE)
		{
			SteamSectionEnd = EngineIniText.Len();
		}
		FString SteamSectionContent = EngineIniText.Mid(SteamSectionStart, SteamSectionEnd - SteamSectionStart);
		if (!SteamSectionContent.Contains(TEXT("bEnabled=false")))
		{
			if (SteamSectionContent.Contains(TEXT("bEnabled=True")))
			{
				SteamSectionContent.ReplaceInline(TEXT("bEnabled=True"), TEXT("bEnabled=false"));
			}
			else
			{
				SteamSectionContent += TEXT("\nbEnabled=false");
			}
			EngineIniText.ReplaceInline(*EngineIniText.Mid(SteamSectionStart, SteamSectionEnd - SteamSectionStart), *SteamSectionContent);
			bConfigChanged = true;
		}
	}

	// Configure NetDriverDefinitions for EOS
	FString EngineSection = TEXT("[/Script/Engine.Engine]");
	if (!EngineIniText.Contains(TEXT("+NetDriverDefinitions=(DefName=\"GameNetDriver\",DriverClassName=\"/Script/OnlineSubsystemEOK.NetDriverEOK\"")))
	{
		if (EngineIniText.Contains(EngineSection))
		{
			int32 EngineSectionStart = EngineIniText.Find(EngineSection);
			int32 EngineSectionEnd = EngineIniText.Find(TEXT("\n["), ESearchCase::IgnoreCase, ESearchDir::FromStart, EngineSectionStart + 1);
			if (EngineSectionEnd == INDEX_NONE)
			{
				EngineSectionEnd = EngineIniText.Len();
			}
			FString EngineSectionContent = EngineIniText.Mid(EngineSectionStart, EngineSectionEnd - EngineSectionStart);
			if (!EngineSectionContent.Contains(TEXT("NetDriverDefinitions")))
			{
				EngineSectionContent += TEXT("\n!NetDriverDefinitions=ClearArray\n+NetDriverDefinitions=(DefName=\"GameNetDriver\",DriverClassName=\"/Script/OnlineSubsystemEOK.NetDriverEOK\",DriverClassNameFallback=\"/Script/OnlineSubsystemUtils.IpNetDriver\")\n");
				EngineIniText.ReplaceInline(*EngineIniText.Mid(EngineSectionStart, EngineSectionEnd - EngineSectionStart), *EngineSectionContent);
				bConfigChanged = true;
			}
		}
		else
		{
			EngineIniText += TEXT("\n[/Script/Engine.Engine]\n!NetDriverDefinitions=ClearArray\n+NetDriverDefinitions=(DefName=\"GameNetDriver\",DriverClassName=\"/Script/OnlineSubsystemEOK.NetDriverEOK\",DriverClassNameFallback=\"/Script/OnlineSubsystemUtils.IpNetDriver\")\n");
			bConfigChanged = true;
		}
	}

	if (bConfigChanged)
	{
		if (!FFileHelper::SaveStringToFile(EngineIniText, *EngineIniPath))
		{
			UE_LOG(LogEMLEditor, Error, TEXT("Failed to write DefaultEngine.ini to: %s"), *EngineIniPath);
			return false;
		}
		UE_LOG(LogEMLEditor, Log, TEXT("Successfully configured DefaultEngine.ini for EOS"));
	}

	return true;
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FEMLEditorModule, EMLEditor)

