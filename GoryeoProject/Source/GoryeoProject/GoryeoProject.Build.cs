// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class GoryeoProject : ModuleRules
{
	public GoryeoProject(ReadOnlyTargetRules Target) : base(Target)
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
			"ImageCore",
			"MeshDescription",
			"StaticMeshDescription",
			"AudioExtensions"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"GoryeoProject",
			"GoryeoProject/Variant_Horror",
			"GoryeoProject/Variant_Horror/UI",
			"GoryeoProject/Variant_Shooter",
			"GoryeoProject/Variant_Shooter/AI",
			"GoryeoProject/Variant_Shooter/UI",
			"GoryeoProject/Variant_Shooter/Weapons"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
