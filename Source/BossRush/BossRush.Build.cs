// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class BossRush : ModuleRules
{
	public BossRush(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// 기능 폴더 기준 include 경로 사용 (예: #include "Core/HBGameMode.h")
		PublicIncludePaths.Add(ModuleDirectory);

		// 브랜치 사이 Build.cs 충돌을 막기 위해 필요한 모듈을 처음부터 한 번에 넣어 둠
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"UMG",
			"Slate",
			"SlateCore",
			"AIModule",
			// 커스텀 BT 노드(UBTTaskNode 등)가 IGameplayTaskOwnerInterface를 링크하려면 필요
			"GameplayTasks",
			"NavigationSystem",
			"GameplayTags",
			"NetCore"
		});
	}
}
