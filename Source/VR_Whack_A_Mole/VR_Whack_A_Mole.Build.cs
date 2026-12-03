// Fill out your copyright notice in the Description page of Project Settings.

using UnrealBuildTool;

public class VR_Whack_A_Mole : ModuleRules
{
	public VR_Whack_A_Mole(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "UMG" });

		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore", "WhackAMoleAnim" });
	}
}
