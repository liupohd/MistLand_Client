// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class MistLand_Client : ModuleRules
{
	public MistLand_Client(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
	
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput" });

		PrivateDependencyModuleNames.AddRange(new string[] { "Sockets", "Networking", "MoviePlayer", "Slate", "SlateCore", "HTTP", "Json" });

		// Windows Credential Manager stores only the refresh credential.
		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			PublicSystemLibraries.Add("Advapi32.lib");
		}

		// Boot loading screen uses the native MoviePlayer with a pure Slate widget.
		
		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
