#pragma once

#include "CoreMinimal.h"
#include "HBRushTypes.generated.h"

/** 러시 진행 단계. 전환은 AHBGameMode만 하고 AHBGameState가 복제한다. 보스 단계는 CurrentBossIndex로 구분한다. */
UENUM(BlueprintType)
enum class EHBRushPhase : uint8
{
	Hub,
	Ready,
	Boss,
	Maintenance,
	Result
};

/** 플레이어 생존 상태. AHBPlayerState가 복제한다. */
UENUM(BlueprintType)
enum class EHBPlayerLifeState : uint8
{
	Alive,
	Downed,
	Dead
};
