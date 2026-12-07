#pragma once

#include "CoreMinimal.h"
#include "HBCombatTypes.generated.h"

class AController;

/** 피격 부위. 배율은 DT_HitZoneMultiplier에서 읽는다 (Row Name = 이 enum 이름). */
UENUM(BlueprintType)
enum class EHBHitZone : uint8
{
	Body,
	Head,
	Limb,
	WeakPoint,
	Armor
};

/** 피해 종류. Fire / Electric은 v0.3. */
UENUM(BlueprintType)
enum class EHBDamageType : uint8
{
	Ballistic,
	Explosive,
	Fire,
	Electric
};

/**
 * 피해 한 번의 정보. 무기 → 맞은 액터의 IHBDamageable::ApplyDamage → UHBHealthComponent::ApplyDamage로 전달된다.
 * 필드는 공용 규격 확정(작업 순서 7단계) 때 Combat·Core가 합의해서 늘린다.
 */
USTRUCT(BlueprintType)
struct BOSSRUSH_API FHBDamageInfo
{
	GENERATED_BODY()

	/** 부위 배율을 적용하기 전 피해량 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage")
	float BaseDamage = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage")
	EHBHitZone HitZone = EHBHitZone::Body;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage")
	EHBDamageType DamageType = EHBDamageType::Ballistic;

	/** 피해를 직접 일으킨 액터 (무기, 투사체, 보스) */
	UPROPERTY(BlueprintReadWrite, Category = "Damage")
	TObjectPtr<AActor> DamageCauser = nullptr;

	/** 피해를 준 쪽의 컨트롤러 (어그로, 히트마커용) */
	UPROPERTY(BlueprintReadWrite, Category = "Damage")
	TObjectPtr<AController> InstigatorController = nullptr;
};
