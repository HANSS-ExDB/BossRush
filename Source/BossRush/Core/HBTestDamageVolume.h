#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Types/HBCombatTypes.h"
#include "HBTestDamageVolume.generated.h"

class UBoxComponent;

/**
 * 개발용 테스트 피해 액터. 상자 안에 겹친 IHBDamageable 액터에게 Interval마다 Damage를 준다 (서버 전용).
 * 무기 없이 다운·소생·사망·전멸을 시험할 때 쓴다. BP 자식(BP_TestDamageVolume)에서 값을 바꾼다.
 */
UCLASS()
class BOSSRUSH_API AHBTestDamageVolume : public AActor
{
	GENERATED_BODY()

public:
	AHBTestDamageVolume();

protected:
	virtual void BeginPlay() override;

	/** 겹친 액터 전부에 한 번 피해 (서버 타이머) */
	void ApplyDamageToOverlapping();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> Box;

	/** 한 번에 주는 피해 (배율 적용 전) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage", meta = (ClampMin = "0.0"))
	float Damage = 20.0f;

	/** 피해 간격 (초) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage", meta = (ClampMin = "0.05"))
	float Interval = 1.0f;

	/** 맞은 부위 (부위 배율 시험용) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage")
	EHBHitZone HitZone = EHBHitZone::Body;

	FTimerHandle DamageTimer;
};
