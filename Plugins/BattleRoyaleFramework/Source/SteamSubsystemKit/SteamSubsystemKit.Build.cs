// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

using System;
using UnrealBuildTool;

public class SteamSubsystemKit : ModuleRules
{
	public SteamSubsystemKit(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;
		
		//Always change this to true if you want to use the engine steam subsystem which you would need normally for using the Github version of the plugin
		// Set to true to use engine's built-in Steamworks SDK (recommended)
		// Set to false if you have a separate SteamSdk plugin installed
		bool bUseEngineSteam = true;
		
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
				"CoreOnline",
				"OnlineSubsystem",
				"OnlineSubsystemUtils",
				"Networking"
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
				"DeveloperSettings",
				"Projects",
				"HTTP",
				"Json",
				"JsonUtilities",
				"OnlineSubsystemSteam",
				"AudioExtensions",
				"AudioMixer"
				// ... add private dependencies that you statically link with here ...	
			}
			);
		
		if (Target.bBuildEditor)
		{
			PrivateDependencyModuleNames.AddRange(
				new string[] {
					"UnrealEd",
					"ToolMenus",
					"EditorFramework"
				}
			);
		}

		if (bUseEngineSteam)
		{
			PublicDefinitions.Add("WITH_ENGINE_STEAM=1");
			PublicDefinitions.Add("WITH_STEAMKIT=1");
			// Removed from the Steamworks SDK bundled with UE 5.8.
			PublicDefinitions.Add("WITH_STEAM_LEGACY_FRIENDS=0");
			if (Target.Platform == UnrealTargetPlatform.Win64 || Target.Platform == UnrealTargetPlatform.Linux || Target.Platform == UnrealTargetPlatform.Mac)
			{
				Console.WriteLine("SteamSubsystemKit: Game build, enabling ONLINESUBSYSTEMSTEAM_PACKAGE");
				PublicDefinitions.Add("ONLINESUBSYSTEMSTEAM_PACKAGE=1");
				AddEngineThirdPartyPrivateStaticDependencies(Target, "Steamworks");
				
				// Automatically include steam_api64.dll and create steam_appid.txt during packaging (Windows only)
				if (Target.Platform == UnrealTargetPlatform.Win64)
				{
					// The OnlineSubsystemSteam plugin automatically stages steam_api64.dll to Engine/Binaries/ThirdParty/Steamworks/...
					// We need to ensure it's also copied to the executable directory during staging
					// This is handled by the editor module hooking into the staging process
					Console.WriteLine("SteamSubsystemKit: Steam DLL will be automatically staged and copied to executable directory during packaging");
				}
			}
			else
			{
				Console.WriteLine("SteamSubsystemKit: Editor build, disabling ONLINESUBSYSTEMSTEAM_PACKAGE");
				PublicDefinitions.Add("ONLINESUBSYSTEMSTEAM_PACKAGE=0");
			}
		}
		else
		{
			PublicDefinitions.Add("ONLINESUBSYSTEMSTEAM_PACKAGE=1");
			PublicDefinitions.Add("WITH_ENGINE_STEAM=0");
			PublicDependencyModuleNames.Add("SteamSdk");
		}
	}
}
