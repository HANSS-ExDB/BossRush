#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "HBBossDataAsset.generated.h"

class ACharacter;

/**
 * 보스 설정. 보스 하나에 에셋 하나 (DA_Boss_01, DA_Boss_02 … 최대 5개, 이름은 보스 기획 후 정함).
 * UHBRushDataAsset이 참조할 최소 필드만 둔다. 체력, 페이즈, 패턴, 약점, 드롭 필드는 Boss 파트에서 추가한다.
 */
UCLASS(BlueprintType)
class BOSSRUSH_API UHBBossDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** 드롭·UI에서 쓰는 키 (예: Boss_01) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss")
	FName BossId = NAME_None;

	/** 보스 체력바·정비 화면 이름 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss")
	FText DisplayName;

	/** 스폰할 보스 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss")
	TSubclassOf<ACharacter> BossClass;
};
