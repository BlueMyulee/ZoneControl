// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class ZoneControl : ModuleRules
{
	public ZoneControl(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"UMG",
			"Slate"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"ZoneControl",
			"ZoneControl/Variant_Platforming",
			"ZoneControl/Variant_Platforming/Animation",
			"ZoneControl/Variant_Combat",
			"ZoneControl/Variant_Combat/AI",
			"ZoneControl/Variant_Combat/Animation",
			"ZoneControl/Variant_Combat/Gameplay",
			"ZoneControl/Variant_Combat/Interfaces",
			"ZoneControl/Variant_Combat/UI",
			"ZoneControl/Variant_SideScrolling",
			"ZoneControl/Variant_SideScrolling/AI",
			"ZoneControl/Variant_SideScrolling/Gameplay",
			"ZoneControl/Variant_SideScrolling/Interfaces",
			"ZoneControl/Variant_SideScrolling/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
