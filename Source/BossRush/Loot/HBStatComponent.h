#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Types/HBItemTypes.h"
#include "HBStatComponent.generated.h"

class UHBItemDefinition;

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

	// 지정된 능력치의 기본값을 설정한다.
	// 이미 등록된 능력치라면 기존 값을 변경한다.
	UFUNCTION(BlueprintCallable, Category = "Stat")
	void SetBaseStat(EHBStat Stat, float Value);

	// 지정된 능력치의 기본값을 조회한다.
	// 데이터를 변경하지 않으므로 const 함수로 선언한다.
	UFUNCTION(BlueprintPure, Category = "Stat")
	float GetBaseStat(EHBStat Stat) const;

	// 장비, 모드, 강화 등에서 발생하는 능력치 수정치를 추가한다.
	UFUNCTION(BlueprintCallable, Category = "Stat")
	void AddModifier(const FHBStatModifier& Modifier);

	// 특정 능력치 수정치 하나를 제거한다.
	// 제거에 성공하면 true, 실패하면 false를 반환한다.
	UFUNCTION(BlueprintCallable, Category = "Stat")
	bool RemoveModifier(const FHBStatModifier& Modifier);

	// 적용 중인 모든 능력치 수정치를 제거한다.
	UFUNCTION(BlueprintCallable, Category = "Stat")
	void ClearModifiers();

	// 기본 능력치에 모든 수정치를 적용한 최종 능력치를 반환한다.
	UFUNCTION(BlueprintPure, Category = "Stat")
	float GetFinalStat(EHBStat Stat) const;

	// ==========================================
	// 아이템 능력치 연동
	// ==========================================

	// 아이템 데이터 에셋에 저장된 모든 능력치 수정치를 적용한다.
	UFUNCTION(BlueprintCallable, Category = "Stat|Item")
	void ApplyItemModifiers(const UHBItemDefinition* ItemDefinition);

	// 아이템 데이터 에셋에 저장된 능력치 수정치를 제거한다.
	UFUNCTION(BlueprintCallable, Category = "Stat|Item")
	void RemoveItemModifiers(const UHBItemDefinition* ItemDefinition);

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



