// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#include "SteamSubsystemKit.h"
#include "SSKLicenseManager.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "Misc/ConfigCacheIni.h"
#include "HAL/PlatformFilemanager.h"
#include "GenericPlatform/GenericPlatformFile.h"
#include "HAL/PlatformProcess.h"
#include "../Settings/SSKSettings.h"

#define LOCTEXT_NAMESPACE "FSteamSubsystemKitModule"

DEFINE_LOG_CATEGORY_STATIC(LogSteamSubsystemKit, Log, All);

void FSteamSubsystemKitModule::StartupModule()
{
	// This code will execute after your module is loaded into memory; the exact timing is specified in the .uplugin file per-module
	FSSKLicenseManager::Get().Initialize();

	if (!FSSKLicenseManager::Get().IsLicensed())
	{
		UE_LOG(LogSteamSubsystemKit, Warning, TEXT("Steam Subsystem Kit is locked: %s"),
			*FSSKLicenseManager::Get().GetStatusText().ToString());
	}

	ConfigureOnlineSubsystemSteam();
}

void FSteamSubsystemKitModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.
	FSSKLicenseManager::Get().Shutdown();
}

void FSteamSubsystemKitModule::ConfigureOnlineSubsystemSteam() const
{
	FString EngineIniPath = FPaths::ProjectConfigDir() / TEXT("DefaultEngine.ini");
	FString EngineIniText;

	if (FFileHelper::LoadFileToString(EngineIniText, *EngineIniPath))
	{
		FString SectionName = TEXT("/Script/SteamSubsystemKit.SSKSettings");
		FString KeyName = TEXT("bAutomaticallySetupSSK");
		bool bAutomaticallySetupSSK = false;
		
		// Read the value from the ini file
		if (GConfig->GetBool(*SectionName, *KeyName, bAutomaticallySetupSSK, GEngineIni) && bAutomaticallySetupSSK)
		{
			UE_LOG(LogSteamSubsystemKit, Log, TEXT("Automatically setting up OnlineSubsystemSteam"));
			bool bConfigChanged = false;

			// Ensure SSKSettings section exists with bAutomaticallySetupSSK=true
			FString SSKSettingsSection = TEXT("[/Script/SteamSubsystemKit.SSKSettings]");
			if (!EngineIniText.Contains(SSKSettingsSection))
			{
				EngineIniText += TEXT("\n") + SSKSettingsSection + TEXT("\n");
				EngineIniText += TEXT("bAutomaticallySetupSSK=true\n");
				bConfigChanged = true;
			}
			else
			{
				// Section exists, check if bAutomaticallySetupSSK is set correctly
				int32 SectionStart = EngineIniText.Find(SSKSettingsSection);
				int32 SectionEnd = EngineIniText.Find(TEXT("\n["), ESearchCase::IgnoreCase, ESearchDir::FromStart, SectionStart + 1);
				if (SectionEnd == INDEX_NONE)
				{
					SectionEnd = EngineIniText.Len();
				}
				FString SectionContent = EngineIniText.Mid(SectionStart, SectionEnd - SectionStart);
				if (!SectionContent.Contains(TEXT("bAutomaticallySetupSSK=true")))
				{
					// Replace any existing bAutomaticallySetupSSK value or add it
					int32 KeyIndex = SectionContent.Find(TEXT("bAutomaticallySetupSSK="));
					if (KeyIndex != INDEX_NONE)
					{
						int32 LineEndIndex = SectionContent.Find(TEXT("\n"), ESearchCase::IgnoreCase, ESearchDir::FromStart, KeyIndex);
						if (LineEndIndex == INDEX_NONE)
						{
							LineEndIndex = SectionContent.Len();
						}
						FString ExistingLine = SectionContent.Mid(KeyIndex, LineEndIndex - KeyIndex);
						SectionContent.ReplaceInline(*ExistingLine, TEXT("bAutomaticallySetupSSK=true"));
						EngineIniText.ReplaceInline(*EngineIniText.Mid(SectionStart, SectionEnd - SectionStart), *SectionContent);
					}
					else
					{
						EngineIniText.InsertAt(SectionEnd, TEXT("bAutomaticallySetupSSK=true\n"));
					}
					bConfigChanged = true;
				}
			}

			// Check if [OnlineSubsystemSteam] section exists and add it if not
			if (!EngineIniText.Contains(TEXT("[OnlineSubsystemSteam]")))
			{
				EngineIniText += TEXT("\n[OnlineSubsystemSteam]\nbEnabled=True\nSteamAppId=480\nSteamDevAppId=480\nGameVersion=1.0.0.0\nbRelaunchInSteam=False\nGameServerPort=7777\nP2PConnectionTimeout=120\nBranchName=\nServerName=\nServerDescription=\nServerGameDir=\n");
				bConfigChanged = true;
			}
			else
			{
				// Section exists, ensure bEnabled=True
				int32 SectionStart = EngineIniText.Find(TEXT("[OnlineSubsystemSteam]"));
				int32 SectionEnd = EngineIniText.Find(TEXT("\n["), ESearchCase::IgnoreCase, ESearchDir::FromStart, SectionStart + 1);
				if (SectionEnd == INDEX_NONE)
				{
					SectionEnd = EngineIniText.Len();
				}
				FString SectionContent = EngineIniText.Mid(SectionStart, SectionEnd - SectionStart);
				if (!SectionContent.Contains(TEXT("bEnabled=True")) && !SectionContent.Contains(TEXT("bEnabled=true")))
				{
					// Check if bEnabled exists with different value
					int32 EnabledIndex = SectionContent.Find(TEXT("bEnabled="));
					if (EnabledIndex != INDEX_NONE)
					{
						int32 LineEndIndex = SectionContent.Find(TEXT("\n"), ESearchCase::IgnoreCase, ESearchDir::FromStart, EnabledIndex);
						if (LineEndIndex == INDEX_NONE)
						{
							LineEndIndex = SectionContent.Len();
						}
						FString ExistingLine = SectionContent.Mid(EnabledIndex, LineEndIndex - EnabledIndex);
						SectionContent.ReplaceInline(*ExistingLine, TEXT("bEnabled=True"));
						EngineIniText.ReplaceInline(*EngineIniText.Mid(SectionStart, SectionEnd - SectionStart), *SectionContent);
					}
					else
					{
						EngineIniText.InsertAt(SectionEnd, TEXT("bEnabled=True\n"));
					}
					bConfigChanged = true;
				}
			}

			// Disable EOK to prevent conflicts
			FString OnlineSubsystemEOKSection = TEXT("[OnlineSubsystemEOK]");
			if (EngineIniText.Contains(OnlineSubsystemEOKSection))
			{
				int32 SectionStart = EngineIniText.Find(OnlineSubsystemEOKSection);
				int32 SectionEnd = EngineIniText.Find(TEXT("\n["), ESearchCase::IgnoreCase, ESearchDir::FromStart, SectionStart + 1);
				if (SectionEnd == INDEX_NONE)
				{
					SectionEnd = EngineIniText.Len();
				}
				FString SectionContent = EngineIniText.Mid(SectionStart, SectionEnd - SectionStart);
				if (!SectionContent.Contains(TEXT("bEnabled=false")) && !SectionContent.Contains(TEXT("bEnabled=False")))
				{
					// Check if bEnabled exists
					int32 EnabledIndex = SectionContent.Find(TEXT("bEnabled="));
					if (EnabledIndex != INDEX_NONE)
					{
						int32 LineEndIndex = SectionContent.Find(TEXT("\n"), ESearchCase::IgnoreCase, ESearchDir::FromStart, EnabledIndex);
						if (LineEndIndex == INDEX_NONE)
						{
							LineEndIndex = SectionContent.Len();
						}
						FString ExistingLine = SectionContent.Mid(EnabledIndex, LineEndIndex - EnabledIndex);
						SectionContent.ReplaceInline(*ExistingLine, TEXT("bEnabled=false"));
						EngineIniText.ReplaceInline(*EngineIniText.Mid(SectionStart, SectionEnd - SectionStart), *SectionContent);
					}
					else
					{
						EngineIniText.InsertAt(SectionEnd, TEXT("bEnabled=false\n"));
					}
					bConfigChanged = true;
					UE_LOG(LogSteamSubsystemKit, Log, TEXT("Disabled OnlineSubsystemEOK to prevent conflicts with Steam"));
				}
			}

			// Update [OnlineSubsystem] section - ALWAYS ensure DefaultPlatformService=Steam
			FString OnlineSubsystemSection = TEXT("[OnlineSubsystem]");
			if (EngineIniText.Contains(OnlineSubsystemSection))
			{
				// Find the existing DefaultPlatformService entry and ALWAYS update it to Steam
				int32 SectionStart = EngineIniText.Find(OnlineSubsystemSection);
				int32 SectionEnd = EngineIniText.Find(TEXT("\n["), ESearchCase::IgnoreCase, ESearchDir::FromStart, SectionStart + 1);

				if (SectionEnd == INDEX_NONE)
				{
					SectionEnd = EngineIniText.Len();
				}

				FString OnlineSubsystemContent = EngineIniText.Mid(SectionStart, SectionEnd - SectionStart);
				
				// Always check and update DefaultPlatformService to Steam (even if it's already set)
				int32 DefaultPlatformServiceIndex = OnlineSubsystemContent.Find(TEXT("DefaultPlatformService="));
				if (DefaultPlatformServiceIndex != INDEX_NONE)
				{
					// Replace the existing DefaultPlatformService value (even if it's already Steam)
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
						UE_LOG(LogSteamSubsystemKit, Log, TEXT("Updated DefaultPlatformService to Steam (was set to different value)"));
					}
				}
				else
				{
					// Add the DefaultPlatformService setting
					OnlineSubsystemContent += TEXT("\nDefaultPlatformService=Steam");
					EngineIniText.ReplaceInline(*EngineIniText.Mid(SectionStart, SectionEnd - SectionStart), *OnlineSubsystemContent);
					bConfigChanged = true;
					UE_LOG(LogSteamSubsystemKit, Log, TEXT("Added DefaultPlatformService=Steam"));
				}
			}
			else
			{
				// Add the [OnlineSubsystem] section
				EngineIniText += TEXT("\n[OnlineSubsystem]\nDefaultPlatformService=Steam\n");
				bConfigChanged = true;
				UE_LOG(LogSteamSubsystemKit, Log, TEXT("Created [OnlineSubsystem] section with DefaultPlatformService=Steam"));
			}

			// Update NetDriverDefinitions section (version-specific)
#if ENGINE_MAJOR_VERSION >= 5 && ENGINE_MINOR_VERSION >= 6
			// UE 5.6+ uses [/Script/Engine.Engine] and requires /Script/ prefix for class paths
			if (!EngineIniText.Contains(TEXT("[/Script/Engine.Engine]")))
			{
				EngineIniText += TEXT("\n[/Script/Engine.Engine]\n");

				// Update NetDriverDefinitions in [/Script/Engine.Engine] section
				FString NetDriverDefinitions = FString::Printf(
					TEXT("!NetDriverDefinitions=ClearArray\n+NetDriverDefinitions=(DefName=\"GameNetDriver\",DriverClassName=\"/Script/SteamSockets.SteamSocketsNetDriver\",DriverClassNameFallback=\"/Script/OnlineSubsystemUtils.IpNetDriver\")\n")
				);
				EngineIniText += NetDriverDefinitions;

				bConfigChanged = true;
			}
#else
			// UE 5.5 and below use [/Script/Engine.GameEngine] and old class path format
			if (!EngineIniText.Contains(TEXT("[/Script/Engine.GameEngine]")))
			{
				EngineIniText += TEXT("\n[/Script/Engine.GameEngine]\n");

				// Update NetDriverDefinitions in [/Script/Engine.GameEngine] section
				FString NetDriverDefinitions = FString::Printf(
					TEXT("!NetDriverDefinitions=ClearArray\n+NetDriverDefinitions=(DefName=\"GameNetDriver\",DriverClassName=\"SteamSockets.SteamSocketsNetDriver\",DriverClassNameFallback=\"OnlineSubsystemUtils.IpNetDriver\")\n")
				);
				EngineIniText += NetDriverDefinitions;

				bConfigChanged = true;
			}
#endif

			// Add SteamNetDriver section
			FString SteamNetDriverSection = TEXT("[/Script/OnlineSubsystemSteam.SteamNetDriver]");
			if (!EngineIniText.Contains(SteamNetDriverSection))
			{
				EngineIniText += TEXT("\n") + SteamNetDriverSection + TEXT("\n");
				EngineIniText += TEXT("NetConnectionClassName=/Script/SteamSockets.SteamSocketsNetConnection\n");
				bConfigChanged = true;
			}

			// Add ConsoleVariables section for network handshake
			FString ConsoleVariablesSection = TEXT("[ConsoleVariables]");
			if (!EngineIniText.Contains(ConsoleVariablesSection))
			{
				EngineIniText += TEXT("\n") + ConsoleVariablesSection + TEXT("\n");
				EngineIniText += TEXT("net.CurrentHandshakeVersion=2\n");
				EngineIniText += TEXT("net.MinHandshakeVersion=2\n");
				bConfigChanged = true;
			}
			else
			{
				// Section exists, check if handshake versions are present
				int32 SectionStart = EngineIniText.Find(ConsoleVariablesSection);
				int32 SectionEnd = EngineIniText.Find(TEXT("\n["), ESearchCase::IgnoreCase, ESearchDir::FromStart, SectionStart + 1);
				if (SectionEnd == INDEX_NONE)
				{
					SectionEnd = EngineIniText.Len();
				}
				FString SectionContent = EngineIniText.Mid(SectionStart, SectionEnd - SectionStart);
				if (!SectionContent.Contains(TEXT("net.CurrentHandshakeVersion")))
				{
					int32 InsertPos = SectionEnd;
					EngineIniText.InsertAt(InsertPos, TEXT("net.CurrentHandshakeVersion=2\nnet.MinHandshakeVersion=2\n"));
					bConfigChanged = true;
				}
			}

			// Add IpNetDriver fallback settings
			FString IpNetDriverSection = TEXT("[/Script/OnlineSubsystemUtils.IpNetDriver]");
			if (!EngineIniText.Contains(IpNetDriverSection))
			{
				EngineIniText += TEXT("\n") + IpNetDriverSection + TEXT("\n");
				EngineIniText += TEXT("MaxClientRate=1000000000\n");
				EngineIniText += TEXT("MaxInternetClientRate=1000000000\n");
				EngineIniText += TEXT("InitialConnectTimeout=120.0\n");
				bConfigChanged = true;
			}

			// Create steam_appid.txt file (required by Steam SDK)
			// In packaged builds, this must be next to the executable
			// In editor builds, it goes in Binaries/Win64
			FString SteamAppIdPath;
			FString BinariesDir;
			
			// Check if we're in a packaged build
			#if IS_PROGRAM || UE_BUILD_SHIPPING || UE_BUILD_TEST
				// Packaged build: place next to executable
				FString ExecutablePath = FPlatformProcess::ExecutablePath();
				FString ExecutableDir = FPaths::GetPath(ExecutablePath);
				SteamAppIdPath = ExecutableDir / TEXT("steam_appid.txt");
				BinariesDir = ExecutableDir;
			#else
				// Editor build: place in Binaries/Win64
				BinariesDir = FPaths::ProjectDir() / TEXT("Binaries") / TEXT("Win64");
				SteamAppIdPath = BinariesDir / TEXT("steam_appid.txt");
			#endif
			
			// Get SteamAppId from config (default to 480 if not found)
			int32 SteamAppId = 480;
			if (!GConfig->GetInt(TEXT("OnlineSubsystemSteam"), TEXT("SteamAppId"), SteamAppId, GEngineIni))
			{
				// Fallback: try to read from DefaultEngine.ini directly
				FString ConfigValue;
				if (GConfig->GetString(TEXT("OnlineSubsystemSteam"), TEXT("SteamAppId"), ConfigValue, GEngineIni))
				{
					SteamAppId = FCString::Atoi(*ConfigValue);
				}
			}
			
			// Create directory if it doesn't exist
			IFileManager::Get().MakeDirectory(*BinariesDir, true);
			
			// Write steam_appid.txt file (create or update)
			FString SteamAppIdContent = FString::Printf(TEXT("%d\n"), SteamAppId);
			if (FFileHelper::SaveStringToFile(SteamAppIdContent, *SteamAppIdPath))
			{
				UE_LOG(LogSteamSubsystemKit, Log, TEXT("Created/updated steam_appid.txt with AppId: %d at %s"), SteamAppId, *SteamAppIdPath);
			}
			else
			{
				UE_LOG(LogSteamSubsystemKit, Error, TEXT("CRITICAL: Failed to create steam_appid.txt at: %s. Steam will not initialize properly!"), *SteamAppIdPath);
			}

			// Save the modified text back to the DefaultEngine.ini file if any changes were made
			if (bConfigChanged)
			{
				if (FFileHelper::SaveStringToFile(EngineIniText, *EngineIniPath))
				{
					UE_LOG(LogSteamSubsystemKit, Log, TEXT("OnlineSubsystemSteam configuration added/updated in DefaultEngine.ini"));
				}
				else
				{
					UE_LOG(LogSteamSubsystemKit, Error, TEXT("Failed to save modified DefaultEngine.ini"));
				}
			}
			else
			{
				UE_LOG(LogSteamSubsystemKit, Log, TEXT("OnlineSubsystemSteam configuration already exists in DefaultEngine.ini"));
			}
		}
		else
		{
			UE_LOG(LogSteamSubsystemKit, Log, TEXT("Automatically setting up OnlineSubsystemSteam is disabled"));
		}
	}
	else
	{
		UE_LOG(LogSteamSubsystemKit, Log, TEXT("Failed to load DefaultEngine.ini"));
	}
}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FSteamSubsystemKitModule, SteamSubsystemKit)

