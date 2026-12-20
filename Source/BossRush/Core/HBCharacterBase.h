#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Interfaces/HBDamageable.h"
#include "HBCharacterBase.generated.h"

class UHBHealthComponent;

/**
 * 플레이어·보스·잡몹 캐릭터의 공통 베이스. 체력 컴포넌트와 피해 전달만 가진다.
 * 이동, 카메라, AI는 각 파트의 하위 클래스에서 만든다.
 */
UCLASS(Abstract)
class BOSSRUSH_API AHBCharacterBase : public ACharacter, public IHBDamageable
{
	GENERATED_BODY()

public:
	/** 하위 클래스가 Super(ObjectInitializer.SetDefaultSubobjectClass<...>(...))로 기본 컴포넌트 클래스를 바꿀 수 있게 FObjectInitializer를 받는다. */
	AHBCharacterBase(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	/** IHBDamageable. 기본 동작은 HealthComponent로 그대로 넘긴다. 약점 개폐 같은 처리는 하위 클래스에서 덮어쓴다. */
	virtual void ApplyDamage(const FHBDamageInfo& DamageInfo) override;

	UHBHealthComponent* GetHealthComponent() const { return HealthComponent; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UHBHealthComponent> HealthComponent;
};
