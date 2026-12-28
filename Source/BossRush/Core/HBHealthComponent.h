#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Types/HBCombatTypes.h"
#include "HBHealthComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnHealthChanged, float, CurrentHP, float, MaxHP);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHealthDepleted, const FHBDamageInfo&, LastDamage);

/** 체력 (플레이어·보스·잡몹 공용). 값 변경은 서버에서만 한다. */
UCLASS(ClassGroup = (BossRush), meta = (BlueprintSpawnableComponent))
class BOSSRUSH_API UHBHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHBHealthComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/**
	 * 서버 전용. 주인 액터의 IHBDamageable::ApplyDamage가 부른다.
	 * 부위 배율 적용, 체력 차감, 플레이어가 준 피해면 명중 알림, 0이면 OnHealthDepleted 방송.
	 */
	void ApplyDamage(const FHBDamageInfo& DamageInfo);

	/** 서버 전용 Setter. 값을 바꾸고 OnRep을 직접 호출해 호스트 화면도 갱신한다. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Health")
	void SetHealth(float NewCurrentHP, float NewMaxHP);

	UFUNCTION(BlueprintPure, Category = "Health")
	float GetCurrentHP() const { return CurrentHP; }

	UFUNCTION(BlueprintPure, Category = "Health")
	float GetMaxHP() const { return MaxHP; }

	/** 체력 변화 (UI 바인딩용, 모든 머신) */
	UPROPERTY(BlueprintAssignable, Category = "Health")
	FOnHealthChanged OnHealthChanged;

	/** 체력이 0이 됨 (서버 전용). 주인 액터가 다운·사망 처리를 연결한다. */
	UPROPERTY(BlueprintAssignable, Category = "Health")
	FOnHealthDepleted OnHealthDepleted;

protected:
	UFUNCTION()
	void OnRep_Health();

	/** GameRules의 HitZoneMultiplierTable에서 부위 배율을 읽는다. 표나 행이 없으면 1 (서버 전용) */
	float GetHitZoneMultiplier(EHBHitZone HitZone) const;

	UPROPERTY(ReplicatedUsing = OnRep_Health, VisibleInstanceOnly, Category = "Health")
	float CurrentHP = 100.0f;

	UPROPERTY(ReplicatedUsing = OnRep_Health, VisibleInstanceOnly, Category = "Health")
	float MaxHP = 100.0f;
};
