#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Types/HBItemTypes.h"
#include "HBStatComponent.generated.h"

/**
 * 캐릭터 및 장비의 능력치를 관리하는 컴포넌트
 * 기본 능력치와 능력치 수정치를 저장하고
 * 최종 능력치를 계산하는 역할을 담당한다.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class BOSSRUSH_API UHBStatComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	// 컴포넌트 생성자
	UHBStatComponent();

private:

	/**
	 * 기본 능력치를 저장하는 Map
	 * Key   : 능력치 종류
	 * Value : 기본 능력치 수치
	 *
	 * 예시 : Damage = 25.0f
	 */
	UPROPERTY(EditAnywhere, Category = "Stat")
	TMap<EHBStat, float> BaseStats;

	/**
	 * 장비 및 강화 효과로 발생하는 능력치 수정치 목록
	 * 동일한 능력치에 여러 수정치를 적용할 수 있다.
	 *
	 * 예시 : 공격력 +10, 공격력 +20%
	 */
	UPROPERTY(VisibleAnywhere, Category = "Stat")
	TArray<FHBStatModifier> StatModifiers;
};
