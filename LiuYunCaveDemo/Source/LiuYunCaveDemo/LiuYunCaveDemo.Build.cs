// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class LiuYunCaveDemo : ModuleRules
{
	public LiuYunCaveDemo(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// 把模块根目录加入头文件搜索路径，这样在子文件夹里可以写
		//   #include "Player/LY_PlayerCharacter.h"
		//   #include "LiuYunCaveDemoCharacter.h"
		// 而不必写一长串 ../../ 相对路径。
		PublicIncludePaths.Add(ModuleDirectory);
		RuntimeDependencies.Add("$(TargetOutputDir)/SourceHanSerif-LICENSE.txt", "$(ProjectDir)/../Art/UI/Fonts/SourceHanSerif/LICENSE.txt", StagedFileType.NonUFS);
		PrivateDependencyModuleNames.AddRange(new string[] { "FieldNotification", "SlateCore", "Niagara", "ChaosCloth", "ClothingSystemRuntimeInterface", "ClothingSystemRuntimeCommon" });

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "UMG" });
		PrivateDependencyModuleNames.Add("ProceduralMeshComponent");
	}
}
