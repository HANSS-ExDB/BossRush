#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "HBBossDataAsset.generated.h"

class ACharacter;

/**
 * 보스 설정 (DA_Boss_Charger, DA_Boss_Zone).
 * UHBRushDataAsset이 참조할 최소 필드만 둔다. 체력, 페이즈, 패턴, 약점, 드롭 필드는 Boss 파트에서 추가한다.
 */
UCLASS(BlueprintType)
class BOSSRUSH_API UHBBossDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** 드롭·UI에서 쓰는 키 (예: Boss_Charger) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss")
	FName BossId = NAME_None;

	/** 보스 체력바·정비 화면 이름 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss")
	FText DisplayName;

	/** 스폰할 보스 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss")
	TSubclassOf<ACharacter> BossClass;
};
