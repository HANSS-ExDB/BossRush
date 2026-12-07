#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "HBRushDataAsset.generated.h"

class UHBBossDataAsset;
class UDataTable;
class UWorld;

/** 출격 한 번의 구성 (DA_Rush_01). 보스 수나 순서를 바꿀 때 이 에셋만 바꾼다. */
UCLASS(BlueprintType)
class BOSSRUSH_API UHBRushDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** 등장 순서 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rush")
	TArray<TObjectPtr<UHBBossDataAsset>> Bosses;

	/** 보스별 아레나. Bosses와 같은 순서 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rush")
	TArray<TSoftObjectPtr<UWorld>> ArenaMaps;

	/** 중간 정비 제한 시간 (초) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Maintenance", meta = (ClampMin = "0.0"))
	float MaintenanceTimeLimit = 60.0f;

	/** 정비 보급 회복 키트 수 (초안) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Maintenance", meta = (ClampMin = "0"))
	int32 MaintenanceHealKits = 1;

	/** 완주 보너스 드롭 테이블 (DT_Drop_RushBonus) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Reward")
	TObjectPtr<UDataTable> CompletionBonusTable;

	/** 실패 시 가져가는 재료 비율 (초안) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Reward", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FailMaterialRetainRatio = 0.5f;
};
