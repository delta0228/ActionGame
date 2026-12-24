// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

using UnrealBuildTool;

public class ActionGame_prototype : ModuleRules
{
	public ActionGame_prototype(ReadOnlyTargetRules Target) : base(Target)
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
			"Slate",
			"SlateCore",
			"GameplayAbilities",
			"GameplayTags",
			"GameplayTasks",
			"Niagara",
			"CascadeRuntime"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"ActionGame_prototype",
			"ActionGame_prototype/Variant_Platforming",
			"ActionGame_prototype/Variant_Platforming/Animation",
			"ActionGame_prototype/Variant_Combat",
			"ActionGame_prototype/Variant_Combat/AI",
			"ActionGame_prototype/Variant_Combat/Animation",
			"ActionGame_prototype/Variant_Combat/Gameplay",
			"ActionGame_prototype/Variant_Combat/Interfaces",
			"ActionGame_prototype/Variant_Combat/UI",
			"ActionGame_prototype/Variant_SideScrolling",
			"ActionGame_prototype/Variant_SideScrolling/AI",
			"ActionGame_prototype/Variant_SideScrolling/Gameplay",
			"ActionGame_prototype/Variant_SideScrolling/Interfaces",
			"ActionGame_prototype/Variant_SideScrolling/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
