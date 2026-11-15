// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#include "SSKEditor.h"
#include "DesktopPlatformModule.h"
#include "ToolMenus.h"
#include "SlateCore.h"
#include "EditorStyle.h"
#include "EditorStyleSet.h"
#include "SteamSubsystemKit/Settings/SSKSettings.h"
#include "SSKLicenseActivationWindow.h"
#include "ILauncher.h"
#include "ILauncherServicesModule.h"
#include "Interfaces/ITargetPlatform.h"
#include "Misc/Paths.h"
#include "Misc/CoreDelegates.h"
#include "ISettingsModule.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Framework/Application/SlateApplication.h"
#include "Containers/Ticker.h"
#include "Interfaces/IPluginManager.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/InteractiveProcess.h"
#include "Widgets/Notifications/SNotificationList.h"
#include "HAL/PlatformProcess.h"
#include "SSKIconStyle.h"
#include "Misc/FileHelper.h"
#include "Misc/ConfigCacheIni.h"
#include "TimerManager.h"
#include "Engine/Engine.h"

#define LOCTEXT_NAMESPACE "FSSKEditorModule"

DEFINE_LOG_CATEGORY(LogSSKEditor);

void FSSKEditorModule::StartupModule()
{
	FSSKIconStyle::Initialize();
	// Register a function to be called when the menu system is initialized
	// The callback will be invoked when the menu system is ready, regardless of plugin load order
	UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(
		this, &FSSKEditorModule::RegisterMenuExtensions));

	LicensePostEngineInitHandle = FCoreDelegates::OnPostEngineInit.AddRaw(
		this, &FSSKEditorModule::OnPostEngineInitForLicense);
	
	// Hook into launcher staging completion to automatically copy Steam DLL during packaging
	ILauncherServicesModule& LauncherServicesModule = FModuleManager::LoadModuleChecked<ILauncherServicesModule>(TEXT("LauncherServices"));
	
	// Hook into launcher when it becomes available
	// We'll set up the hook when the launcher worker is created
	// This is done via a delayed callback since the launcher may not exist at startup
	if (GEditor)
	{
		FTimerHandle TimerHandle;
		FTimerDelegate TimerDelegate;
		TimerDelegate.BindLambda([this, &TimerHandle]()
		{
			if (GEditor && GEditor->LauncherWorker.IsValid())
			{
				// Hook into staging completion and final completion
				if (!GEditor->LauncherWorker->OnStageCompleted().IsBoundToObject(this))
				{
					GEditor->LauncherWorker->OnStageCompleted().AddRaw(this, &FSSKEditorModule::OnStagingCompleted);
				}
				if (!GEditor->LauncherWorker->OnCompleted().IsBoundToObject(this))
				{
					GEditor->LauncherWorker->OnCompleted().AddRaw(this, &FSSKEditorModule::OnPackagingCompleted);
				}
				// Clear the timer once we've hooked in
				if (GEditor)
				{
					TSharedPtr<FTimerManager> TimerManager = GEditor->GetTimerManager();
					if (TimerManager.IsValid())
					{
						TimerManager->ClearTimer(TimerHandle);
					}
				}
			}
		});
		
		// Check periodically for launcher worker (every 0.5 seconds, max 60 times = 30 seconds)
		TSharedPtr<FTimerManager> TimerManager = GEditor->GetTimerManager();
		if (TimerManager.IsValid())
		{
			TimerManager->SetTimer(TimerHandle, TimerDelegate, 0.5f, true);
		}
	}
}

void FSSKEditorModule::OnPostEngineInitForLicense()
{
	LicensePanelTickerHandle = FTSTicker::GetCoreTicker().AddTicker(
		FTickerDelegate::CreateLambda([this](float)
		{
			static int32 Attempts = 0;
			++Attempts;

			if (!FSlateApplication::IsInitialized())
			{
				return Attempts < 20;
			}

			SSSKLicenseActivationWindow::TryShowOnEditorStartup();
			LicensePanelTickerHandle.Reset();
			Attempts = 0;
			return false;
		}),
		1.0f);
}

void FSSKEditorModule::ShutdownModule()
{
	if (LicensePostEngineInitHandle.IsValid())
	{
		FCoreDelegates::OnPostEngineInit.Remove(LicensePostEngineInitHandle);
		LicensePostEngineInitHandle.Reset();
	}
	if (LicensePanelTickerHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(LicensePanelTickerHandle);
		LicensePanelTickerHandle.Reset();
	}

	// Unregister the startup function
	UToolMenus::UnRegisterStartupCallback(this);

	// Unregister all our menu extensions
	UToolMenus::UnregisterOwner(this);
	
	FSSKIconStyle::Shutdown();
}

void FSSKEditorModule::RegisterMenuExtensions()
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
		UE_LOG(LogSSKEditor, Warning, TEXT("ToolbarMenu not found!"));
		return;
	}
	FToolMenuSection& ToolbarSection = ToolbarMenu->FindOrAddSection("File");

	FUIAction ComboButtonAction;
	ComboButtonAction.ExecuteAction = FExecuteAction::CreateLambda([] {});
	// Insert after File section - independent of other plugins
	FToolMenuSection& Section = ToolbarMenu->AddSection("SSKSection", LOCTEXT("SSKSection", "Steam Subsystem Kit"), FToolMenuInsert("File", EToolMenuInsertType::After));
	auto ComboButton = FToolMenuEntry::InitComboButton(
		"SSKCustomDropdownName",
		ComboButtonAction,
		FOnGetContent::CreateRaw(this, &FSSKEditorModule::GenerateMenuContent),
		LOCTEXT("SSKCustomDropdown", "Steam Subsystem Kit"),
		LOCTEXT("SSKCustomDropdown_Tooltip", "Steam Subsystem Kit Menu"),
#if ENGINE_MAJOR_VERSION == 5
		FSlateIcon(FSSKIconStyle::GetStyleSetName(), "SSK.PluginAction"),
#else
		FSlateIcon(FSSKIconStyle::GetStyleSetName(), "SSK.PluginAction"),
#endif
		false,
		"SSKCustomDropdownName"
	);
#if ENGINE_MAJOR_VERSION == 5
	ComboButton.StyleNameOverride = "CalloutToolbar";
#endif
	Section.AddEntry(ComboButton);
}

void FSSKEditorModule::OpenSteamAdminPanel()
{
	FString URL = TEXT("https://partner.steamgames.com/");
	FPlatformProcess::LaunchURL(*URL, nullptr, nullptr);
}

void FSSKEditorModule::OnPackageAndDeploySelected()
{
	// Open Project Launcher with SSK profile
	ILauncherServicesModule& LauncherServicesModule = FModuleManager::LoadModuleChecked<ILauncherServicesModule>(TEXT("LauncherServices"));
	ILauncherProfileManagerRef LauncherProfileManagerRef = LauncherServicesModule.GetProfileManager();
	
	if (auto Profile = LauncherProfileManagerRef->FindProfile("SSKProfile"))
	{
		// Project Launcher can be opened manually from Window -> Project Launcher
		FMessageDialog::Open(EAppMsgType::Ok, LOCTEXT("SSKProfileFound", "SSK Profile found. Please open Project Launcher from Window -> Project Launcher and select the SSKProfile."));
	}
	else
	{
		FMessageDialog::Open(EAppMsgType::Ok, LOCTEXT("NoSSKProfile", "SSK Profile not found. Please create a packaging profile first using 'Create/Reset Packaging Profile'."));
	}
}

void FSSKEditorModule::OnLoginToSteamCMD()
{
	// This would typically open a dialog or process for SteamCMD login
	FMessageDialog::Open(EAppMsgType::Ok, LOCTEXT("SteamCMDLogin", "SteamCMD login functionality - to be implemented"));
}

void FSSKEditorModule::OnCreateResetPackagingProfile()
{
	USSKSettings* Settings = GetMutableDefault<USSKSettings>();
	ILauncherServicesModule& LauncherServicesModule = FModuleManager::LoadModuleChecked<ILauncherServicesModule>(TEXT("LauncherServices"));
	ILauncherProfileManagerRef LauncherProfileManagerRef = LauncherServicesModule.GetProfileManager();
	
	if (auto Profile = LauncherProfileManagerRef->FindProfile("SSKProfile"))
	{
		LauncherProfileManagerRef->RemoveProfile(Profile.ToSharedRef());
	}
	
	ILauncherProfilePtr LauncherProfilePtr = LauncherProfileManagerRef->AddNewProfile();
	LauncherProfilePtr->SetName("SSKProfile");
	LauncherProfilePtr->SetBuildConfiguration(EBuildConfiguration::Development);
	LauncherProfilePtr->SetDeploymentMode(ELauncherProfileDeploymentModes::DoNotDeploy);
	LauncherProfilePtr->SetCookMode(ELauncherProfileCookModes::ByTheBook);
	LauncherProfilePtr->AddCookedPlatform("Windows");
	LauncherProfilePtr->SetPackagingMode(ELauncherProfilePackagingModes::Locally);
	LauncherProfilePtr->SetLaunchMode(ELauncherProfileLaunchModes::DoNotLaunch);
	LauncherProfilePtr->SetArchive(true);
	LauncherProfilePtr->SetArchiveDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("SSKBuilds") / TEXT("Windows")));
	LauncherProfileManagerRef->SaveProfile(LauncherProfilePtr.ToSharedRef());
	LauncherProfileManagerRef->SaveSettings();
	
	FMessageDialog::Open(EAppMsgType::Ok, LOCTEXT("ProfileCreated", "Packaging profile created successfully. Please configure the profile in Project Launcher as needed."));
}

void FSSKEditorModule::OpenProjectSettings()
{
	if (ISettingsModule* SettingsModule = FModuleManager::GetModulePtr<ISettingsModule>("Settings"))
	{
		SettingsModule->ShowViewer("Project", "Plugins", "Steam Subsystem Kit");
	}
}

TSharedRef<SWidget> FSSKEditorModule::GenerateMenuContent()
{
	FMenuBuilder MenuBuilder(true, nullptr);

	MenuBuilder.AddMenuEntry(
		LOCTEXT("SteamAdminPanel", "Steamworks Admin Panel"),
		LOCTEXT("SteamAdminPanel_Tooltip", "Open the Steamworks Admin Panel in the browser"),
#if ENGINE_MAJOR_VERSION == 5
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.OpenInBrowser"),
#else
		FSlateIcon(FEditorStyle::GetStyleSetName(), "ContentBrowser.ImportIcon"),
#endif
		FUIAction(FExecuteAction::CreateRaw(this, &FSSKEditorModule::OpenSteamAdminPanel))
	);

	MenuBuilder.AddMenuEntry(
		LOCTEXT("ProjectSettings", "Project Settings"),
		LOCTEXT("ProjectSettings_Tooltip", "Open Steam Subsystem Kit Project Settings"),
#if ENGINE_MAJOR_VERSION == 5
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "EditorPreferences.TabIcon"),
#else
		FSlateIcon(FEditorStyle::GetStyleSetName(), "EditorPreferences.TabIcon"),
#endif
		FUIAction(FExecuteAction::CreateRaw(this, &FSSKEditorModule::OpenProjectSettings))
	);

	MenuBuilder.BeginSection(NAME_None, LOCTEXT("OneClickDeployHeader", "ONE CLICK DEPLOY"));

	MenuBuilder.AddMenuEntry(
		LOCTEXT("PackageAndDeploy", "Package and Deploy"),
		LOCTEXT("PackageAndDeploy_Tooltip", "Package and deploy the game to Steam"),
#if ENGINE_MAJOR_VERSION == 5
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "PlayWorld.RepeatLastLaunch"),
#else
		FSlateIcon(FEditorStyle::GetStyleSetName(), "PlayWorld.RepeatLastLaunch"),
#endif
		FUIAction(FExecuteAction::CreateRaw(this, &FSSKEditorModule::OnPackageAndDeploySelected))
	);

	MenuBuilder.AddMenuEntry(
		LOCTEXT("LoginToSteamCMD", "Login to Steamcmd"),
		LOCTEXT("LoginToSteamCMD_Tooltip", "Login to SteamCMD"),
#if ENGINE_MAJOR_VERSION == 5
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Person"),
#else
		FSlateIcon(FEditorStyle::GetStyleSetName(), "Icons.Person"),
#endif
		FUIAction(FExecuteAction::CreateRaw(this, &FSSKEditorModule::OnLoginToSteamCMD))
	);

	MenuBuilder.AddMenuEntry(
		LOCTEXT("CreateResetProfile", "Create/Reset Packaging Profile"),
		LOCTEXT("CreateResetProfile_Tooltip", "Create or reset the packaging profile"),
#if ENGINE_MAJOR_VERSION == 5
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "MainFrame.PackageProject"),
#else
		FSlateIcon(FEditorStyle::GetStyleSetName(), "MainFrame.PackageProject"),
#endif
		FUIAction(FExecuteAction::CreateRaw(this, &FSSKEditorModule::OnCreateResetPackagingProfile))
	);

	MenuBuilder.EndSection();

	return MenuBuilder.MakeWidget();
}

void FSSKEditorModule::OnStagingCompleted(const FString& StageName, double StageTime)
{
	// Automatically create/copy Steam files during staging phase
	if (StageName.Contains(TEXT("Staging")) || StageName.Contains(TEXT("Package")) || StageName.Contains(TEXT("Deploy")))
	{
		FString StagingDirectory;
		if (GConfig->GetString(TEXT("/Script/DeveloperToolSettings.PlatformsMenuSettings"), TEXT("StagingDirectory"), StagingDirectory, GEditorIni))
		{
			// Remove the "Path=" prefix if present
			StagingDirectory.RemoveFromStart(TEXT("(Path=\""));
			StagingDirectory.RemoveFromEnd(TEXT("\")"));
			StagingDirectory.TrimQuotesInline();
			
			if (!StagingDirectory.IsEmpty() && FPaths::DirectoryExists(StagingDirectory))
			{
				FString ProjectName = FApp::GetProjectName();
				CopySteamFilesToExecutableDirectory(StagingDirectory, ProjectName);
			}
		}
	}
}

void FSSKEditorModule::OnPackagingCompleted(bool bSuccess, double ExecutionTime, int32 ReturnCode)
{
	if (!bSuccess)
	{
		return; // Don't run script if packaging failed
	}
	
	// Get the staging directory from config
	FString StagingDirectory;
	if (GConfig->GetString(TEXT("/Script/DeveloperToolSettings.PlatformsMenuSettings"), TEXT("StagingDirectory"), StagingDirectory, GEditorIni))
	{
		// Remove the "Path=" prefix if present
		StagingDirectory.RemoveFromStart(TEXT("(Path=\""));
		StagingDirectory.RemoveFromEnd(TEXT("\")"));
		StagingDirectory.TrimQuotesInline();
		
		if (!StagingDirectory.IsEmpty() && FPaths::DirectoryExists(StagingDirectory))
		{
			FString ProjectName = FApp::GetProjectName();
			CopySteamFilesToExecutableDirectory(StagingDirectory, ProjectName);
		}
	}
}

void FSSKEditorModule::CopySteamFilesToExecutableDirectory(const FString& StagingDirectory, const FString& ProjectName)
{
	// Find steam_api64.dll in staged Engine directory
	FString SteamDllSource = FPaths::Combine(StagingDirectory, TEXT("Engine"), TEXT("Binaries"), TEXT("ThirdParty"), TEXT("Steamworks"), TEXT("Steamv161"), TEXT("Win64"), TEXT("steam_api64.dll"));
	FString SteamDllDest = FPaths::Combine(StagingDirectory, ProjectName, TEXT("Binaries"), TEXT("Win64"), TEXT("steam_api64.dll"));
	
	if (IFileManager::Get().FileExists(*SteamDllSource))
	{
		// Ensure destination directory exists
		FString DestDir = FPaths::GetPath(SteamDllDest);
		IFileManager::Get().MakeDirectory(*DestDir, true);
		
		// Automatically create/include the DLL in executable directory during staging
		if (IFileManager::Get().Copy(*SteamDllDest, *SteamDllSource, true, true))
		{
			UE_LOG(LogSSKEditor, Log, TEXT("SteamSubsystemKit: ✓ Automatically created steam_api64.dll in executable directory during packaging"));
		}
		else
		{
			UE_LOG(LogSSKEditor, Warning, TEXT("SteamSubsystemKit: Failed to create steam_api64.dll at %s"), *SteamDllDest);
		}
	}
	else
	{
		UE_LOG(LogSSKEditor, Warning, TEXT("SteamSubsystemKit: steam_api64.dll not found at %s"), *SteamDllSource);
	}
	
	// Create steam_appid.txt
	FString SteamAppIdFile = FPaths::Combine(StagingDirectory, ProjectName, TEXT("Binaries"), TEXT("Win64"), TEXT("steam_appid.txt"));
	if (!IFileManager::Get().FileExists(*SteamAppIdFile))
	{
		// Try to read App ID from DefaultEngine.ini
		FString ConfigPath = FPaths::Combine(StagingDirectory, ProjectName, TEXT("Config"), TEXT("DefaultEngine.ini"));
		FString SteamAppId = TEXT("480"); // Default fallback
		
		if (IFileManager::Get().FileExists(*ConfigPath))
		{
			FString ConfigContent;
			if (FFileHelper::LoadFileToString(ConfigContent, *ConfigPath))
			{
				// Extract SteamAppId from config
				FString SearchPattern = TEXT("SteamAppId=");
				int32 StartPos = ConfigContent.Find(SearchPattern);
				if (StartPos != INDEX_NONE)
				{
					StartPos += SearchPattern.Len();
					int32 EndPos = ConfigContent.Find(TEXT("\n"), ESearchCase::CaseSensitive, ESearchDir::FromStart, StartPos);
					if (EndPos == INDEX_NONE)
					{
						EndPos = ConfigContent.Len();
					}
					SteamAppId = ConfigContent.Mid(StartPos, EndPos - StartPos).TrimStartAndEnd();
				}
			}
		}
		
		// Ensure directory exists
		FString AppIdDir = FPaths::GetPath(SteamAppIdFile);
		IFileManager::Get().MakeDirectory(*AppIdDir, true);
		
		// Automatically create the steam_appid.txt file during staging
		if (FFileHelper::SaveStringToFile(SteamAppId, *SteamAppIdFile))
		{
			UE_LOG(LogSSKEditor, Log, TEXT("SteamSubsystemKit: ✓ Automatically created steam_appid.txt with App ID: %s during packaging"), *SteamAppId);
		}
		else
		{
			UE_LOG(LogSSKEditor, Error, TEXT("SteamSubsystemKit: Failed to create steam_appid.txt at %s"), *SteamAppIdFile);
		}
	}
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FSSKEditorModule, SSKEditor)

