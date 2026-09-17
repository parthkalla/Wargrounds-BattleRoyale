// Copyright (c) 2025. All Rights Reserved.

using System;
using EpicGames.Core;
using UnrealBuildTool;

public class ExtremeMultiplayerLobby : ModuleRules
{
	public ExtremeMultiplayerLobby(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;
		
		PublicIncludePaths.AddRange(
			new string[] {
				// ... add public include paths required here ...
			}
			);
				
		
		PrivateIncludePaths.AddRange(
			new string[] {
				// ... add other private include paths required here ...
			}
			);
			
		
		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core", 
				"OnlineSubsystem",
				"OnlineSubsystemUtils",
				"InputCore",
				"UMG",
				"Slate",
				"SlateCore",
				"Json",
				"JsonUtilities",
				// ... add other public dependencies that you statically link with here ...
			}
		);
			
		
		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"CoreUObject",
				"Engine",
				"Slate",
				"SlateCore",
				"CinematicCamera",
				// ... add private dependencies that you statically link with here ...	
			}
		);
		
		
		DynamicallyLoadedModuleNames.AddRange(
			new string[]
			{
				// ... add any modules that your module loads dynamically here ...
			}
			);
		
		// Steam is desktop-only (Win64, Linux, Mac) - never on Android or other mobile platforms
		bool bIsDesktopPlatform = (Target.Platform == UnrealTargetPlatform.Win64) || 
		                           (Target.Platform == UnrealTargetPlatform.Linux) || 
		                           (Target.Platform == UnrealTargetPlatform.Mac);
		
		// Check for Steam plugins in .uproject file (only on desktop platforms)
		bool bOnlineSubsystemSteamEnabled = false;
		if (bIsDesktopPlatform)
		{
			JsonObject RawObject;
			if (JsonObject.TryRead(Target.ProjectFile, out RawObject))
			{
				JsonObject[] pluginObjects;
				if (RawObject.TryGetObjectArrayField("Plugins", out pluginObjects))
				{
					foreach (JsonObject pluginObject in pluginObjects)
					{
						string pluginName;
						pluginObject.TryGetStringField("Name", out pluginName);
						
						bool pluginEnabled;
						pluginObject.TryGetBoolField("Enabled", out pluginEnabled);
						
						if (pluginName == "OnlineSubsystemSteam" && pluginEnabled)
						{
							bOnlineSubsystemSteamEnabled = true;
							break;
						}
					}
				}
			}
			
			// Fallback: Check DefaultEngine.ini for Steam configuration
			if (!bOnlineSubsystemSteamEnabled)
			{
				string DefaultEngineIniPath = System.IO.Path.Combine(Target.ProjectFile.Directory.ToString(), "Config", "DefaultEngine.ini");
				if (System.IO.File.Exists(DefaultEngineIniPath))
				{
					string IniContent = System.IO.File.ReadAllText(DefaultEngineIniPath);
					if (IniContent.Contains("DefaultPlatformService=Steam") && IniContent.Contains("[OnlineSubsystemSteam]"))
					{
						bOnlineSubsystemSteamEnabled = true;
					}
				}
			}
		}
		
		// Configure Steam support based on detected plugins (desktop platforms only)
		if (bIsDesktopPlatform && bOnlineSubsystemSteamEnabled)
		{
			Console.WriteLine("Using OnlineSubsystemSteam (Desktop platform: " + Target.Platform.ToString() + ")");
			PublicDefinitions.Add("USING_STEAM=1");
			PublicDefinitions.Add("USING_ONLINESUBSYSTEMSTEAM=1");
			PublicDependencyModuleNames.AddRange(
				new string[]
				{
					"OnlineSubsystemSteam",
					"SteamSockets",
					"Steamworks"
				});
		}
		else
		{
			if (!bIsDesktopPlatform)
			{
				Console.WriteLine("Not using Steam (Non-desktop platform: " + Target.Platform.ToString() + ")");
			}
			else
			{
				Console.WriteLine("Not using Steam (Plugin not enabled)");
			}
			PublicDefinitions.Add("USING_STEAM=0");
			PublicDefinitions.Add("USING_ONLINESUBSYSTEMSTEAM=0");
		}
	}
}
