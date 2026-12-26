// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class LevelGenerator : ModuleRules
{
	public LevelGenerator(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicIncludePaths.AddRange(
            new string[] { 
				// ... add public include paths required here ...
			}
            );


        PrivateIncludePaths.AddRange(
            new string[] { "LevelGenerator/Private"
				// ... add other private include paths required here ...
			}
            );
        PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "UMG", "Slate", "SlateCore", "NavigationSystem", "AIModule" });

        PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore","RenderCore" });

    }
}
