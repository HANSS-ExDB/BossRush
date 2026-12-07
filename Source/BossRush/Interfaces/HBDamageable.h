#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Types/HBCombatTypes.h"
#include "HBDamageable.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UHBDamageable : public UInterface
{
	GENERATED_BODY()
};

/**
 * 피해를 받을 수 있는 액터 (플레이어, 보스, 잡몹).
 * 무기는 맞은 액터가 이 인터페이스를 구현하면 ApplyDamage를 부른다. 서버에서만 호출한다.
 */
class BOSSRUSH_API IHBDamageable
{
	GENERATED_BODY()

public:
	/** 액터는 받은 피해를 자기 UHBHealthComponent::ApplyDamage로 넘긴다. 약점 개폐 같은 액터별 처리는 넘기기 전에 한다. */
	virtual void ApplyDamage(const FHBDamageInfo& DamageInfo) = 0;
};
