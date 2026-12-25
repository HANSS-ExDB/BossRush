#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameplayTagContainer.h"
#include "Interfaces/HBDamageable.h"
#include "Interfaces/HBInteractable.h"
#include "HBCharacterBase.generated.h"

class AHBPlayerState;
class UHBHealthComponent;

/**
 * 플레이어·보스·잡몹 캐릭터의 공통 베이스. 체력 컴포넌트, 피해 전달, 다운된 플레이어 소생(상호작용)을 가진다.
 * 이동, 카메라, AI는 각 파트의 하위 클래스에서 만든다.
 */
UCLASS(Abstract)
class BOSSRUSH_API AHBCharacterBase : public ACharacter, public IHBDamageable, public IHBInteractable
{
	GENERATED_BODY()

public:
	/** 하위 클래스가 CharacterMovementComponent 등 기본 서브오브젝트 클래스를 바꿀 수 있도록 ObjectInitializer를 받는다. */
	AHBCharacterBase(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	/** IHBDamageable. 기본 동작은 HealthComponent로 그대로 넘긴다. 약점 개폐 같은 처리는 하위 클래스에서 덮어쓴다. */
	virtual void ApplyDamage(const FHBDamageInfo& DamageInfo) override;

	/** IHBInteractable. 다운된 플레이어에게 살아 있는 다른 플레이어가 소생을 건다. 보스·잡몹은 항상 false */
	virtual bool CanInteract(const APawn* Interactor) const override;
	virtual void Interact(APawn* Interactor) override;
	virtual void StopInteract(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override;

	UHBHealthComponent* GetHealthComponent() const { return HealthComponent; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** 상태 태그가 켜져 있는지. 태그는 HBGameplayTags의 State.* 를 쓴다. */
	UFUNCTION(BlueprintPure, Category = "State")
	bool HasStateTag(FGameplayTag Tag) const { return StateTags.HasTagExact(Tag); }

	UFUNCTION(BlueprintPure, Category = "State")
	const FGameplayTagContainer& GetStateTags() const { return StateTags; }

	/**
	 * 상태 태그를 켜거나 끈다. 값이 바뀌면 OnStateTagChanged를 부른다.
	 * 서버에서 부르면 모든 클라이언트에 복제된다. 클라이언트에서 부르면 그 화면에서만 바뀐다 (본인 입력을 먼저 반영할 때만 쓴다).
	 */
	void SetStateTag(FGameplayTag Tag, bool bEnabled);

protected:
	virtual void BeginPlay() override;

	/**
	 * 체력 0 (서버, HealthComponent->OnHealthDepleted). 플레이어면 GameMode에 다운 처리를 맡긴다.
	 * 보스·잡몹은 하위 클래스가 덮어써서 사망 처리를 한다.
	 */
	UFUNCTION()
	virtual void HandleHealthDepleted(const FHBDamageInfo& LastDamage);

	/** 플레이어가 조종 중이면 그 PlayerState (보스·잡몹은 nullptr) */
	AHBPlayerState* GetHBPlayerState() const;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UHBHealthComponent> HealthComponent;

	/** 상태 태그 (코어 시스템 규칙 5). 상태를 bool로 늘리지 않고 여기에 모은다. 직접 바꾸지 말고 SetStateTag를 쓴다. */
	UPROPERTY(ReplicatedUsing = OnRep_StateTags, VisibleInstanceOnly, BlueprintReadOnly, Category = "State")
	FGameplayTagContainer StateTags;

	/**
	 * 태그 하나가 켜지거나 꺼졌을 때 불린다. 서버(SetStateTag)와 클라이언트(복제) 모두에서 불린다.
	 * 하위 클래스가 덮어써서 상태에 맞는 동작을 한다. 덮어쓸 때는 Super::OnStateTagChanged를 먼저 부른다.
	 * (이 클래스가 처음 만든 함수라 여기서는 부를 Super가 없다.)
	 */
	virtual void OnStateTagChanged(FGameplayTag Tag, bool bEnabled) {}

private:
	/** 컨테이너가 통째로 복제되므로 이전 값과 비교해 바뀐 태그마다 OnStateTagChanged를 부른다. */
	UFUNCTION()
	void OnRep_StateTags(const FGameplayTagContainer& OldStateTags);
};
