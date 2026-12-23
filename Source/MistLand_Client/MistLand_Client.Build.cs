// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class MistLand_Client : ModuleRules
{
	public MistLand_Client(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
	
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "UMG" });

		PrivateDependencyModuleNames.AddRange(new string[] { "Sockets", "Networking", "MoviePlayer", "Slate", "SlateCore", "HTTP", "Json" });

		// Credential Manager symbols are resolved dynamically in
		// MistLandRememberMe.cpp, including in Unreal Live Coding patches.

		// Boot loading screen uses the native MoviePlayer with a pure Slate widget.
		
		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
