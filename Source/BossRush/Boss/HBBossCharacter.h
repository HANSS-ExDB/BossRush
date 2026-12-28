#pragma once

#include "CoreMinimal.h"
#include "Core/HBCharacterBase.h"
#include "HBBossCharacter.generated.h"

class AHBBossPart;
class UAnimMontage;
class UBehaviorTree;
class UHBBossDataAsset;
class UHBBossPatternComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBossTargetChanged, AHBBossCharacter*, Boss, AActor*, NewTarget);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBossPartBroken, AHBBossCharacter*, Boss, AHBBossPart*, Part);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnBossWeakPointExposedChanged, bool, bExposed);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnBossStaggeredChanged, bool, bStaggered);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnBossPhaseChanged, int32, NewPhase);

/**
 * 보스 공통 클래스. 보스마다 블루프린트 하나 (BP_Boss_01 …): 메시, 애님, BehaviorTree를 지정한다.
 * 수치(체력, 이동 속도, 패턴 표, 약점 부위)는 BossData(DA_Boss_01)에서 읽는다. 패턴·피해·파괴·처치 판정은 서버에서만 한다.
 *
 * 약점 흐름: 패턴 끝(bExposesWeakPoint) → ExposeWeakPoints → 열린 부위를 쏴서 파괴 → 추가 피해 + 그로기.
 * 그로기 동안에는 남은 부위가 모두 열린다. 시간이 끝나면 닫힌다.
 *
 * 페이즈 흐름: 체력이 BossData의 Phase2HealthRatio 이하 → EnterPhase2 → State.Boss.Phase2 태그 → OnPhaseChanged (모든 머신).
 * 한 번 켜진 태그는 끄지 않는다. 진행 중인 패턴, 약점 열림, 그로기는 건드리지 않는다.
 */
UCLASS(Abstract)
class BOSSRUSH_API AHBBossCharacter : public AHBCharacterBase
{
	GENERATED_BODY()

public:
	AHBBossCharacter(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** 서버 전용. 수치를 BossData로 맞춘다 (체력 가득, 이동 속도). GameMode가 스폰할 때 BeginPlay 전에 부른다 */
	void InitializeFromData(UHBBossDataAsset* InBossData);

	/** 서버 전용. 공격 대상 변경 (AHBBossAIController가 부름). 같은 값이면 아무 일도 안 함 */
	void SetCurrentTarget(AActor* NewTarget);

	/** IHBDamageable. 몸통·머리·팔다리에 맞은 피해. 약점 부위는 AHBBossPart가 받아서 여기로 넘긴다 */
	virtual void ApplyDamage(const FHBDamageInfo& DamageInfo) override;

	/** 처치됐거나 무적이면 false */
	bool CanTakeDamage() const;

	/** 서버 전용. 파괴되지 않은 약점 부위를 Duration초 동안 연다. 이미 열려 있으면 더 늦게 끝나는 쪽을 따른다 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Boss|WeakPoint")
	void ExposeWeakPoints(float Duration);

	/** 서버 전용. 그로기: 패턴을 끊고 AI를 멈춘 뒤 Duration초 뒤 다시 움직인다 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Boss|WeakPoint")
	void Stagger(float Duration);

	/** 서버 전용. AHBBossPart가 부위 체력 0일 때 부른다 */
	void HandlePartBroken(AHBBossPart* Part, const FHBDamageInfo& LastDamage);

	UFUNCTION(BlueprintPure, Category = "Boss")
	UHBBossDataAsset* GetBossData() const { return BossData; }

	UFUNCTION(BlueprintPure, Category = "Boss")
	AActor* GetCurrentTarget() const { return CurrentTarget; }

	UFUNCTION(BlueprintPure, Category = "Boss")
	bool IsDefeated() const { return bDefeated; }

	/** 현재 페이즈 (1 또는 2). 따로 저장하지 않고 상태 태그에서 읽는다 */
	UFUNCTION(BlueprintPure, Category = "Boss")
	int32 GetCurrentPhase() const;

	/** 약점 부위 (파괴된 것도 들어 있음). 클라이언트에서는 아직 도착하지 않은 부위가 nullptr일 수 있다 */
	UFUNCTION(BlueprintPure, Category = "Boss|WeakPoint")
	const TArray<AHBBossPart*>& GetParts() const { return ObjectPtrDecay(Parts); }

	UHBBossPatternComponent* GetPatternComponent() const { return PatternComponent; }
	UBehaviorTree* GetBehaviorTree() const { return BehaviorTree; }

	/** 아래 델리게이트는 모두 모든 머신에서 불린다 (UI·이펙트 바인딩용) */
	UPROPERTY(BlueprintAssignable, Category = "Boss")
	FOnBossTargetChanged OnTargetChanged;

	/** 페이즈가 바뀔 때. 스폰 직후(페이즈 1)에는 불리지 않으므로, 바인딩할 때 GetCurrentPhase로 현재 값을 먼저 읽는다 */
	UPROPERTY(BlueprintAssignable, Category = "Boss")
	FOnBossPhaseChanged OnPhaseChanged;

	UPROPERTY(BlueprintAssignable, Category = "Boss|WeakPoint")
	FOnBossPartBroken OnPartBroken;

	UPROPERTY(BlueprintAssignable, Category = "Boss|WeakPoint")
	FOnBossWeakPointExposedChanged OnWeakPointExposedChanged;

	UPROPERTY(BlueprintAssignable, Category = "Boss|WeakPoint")
	FOnBossStaggeredChanged OnStaggeredChanged;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void OnStateTagChanged(FGameplayTag Tag, bool bEnabled) override;

	/** 체력 0 (서버). AI와 패턴을 멈추고 GameMode에 처치를 알린다 */
	virtual void HandleHealthDepleted(const FHBDamageInfo& LastDamage) override;

	UFUNCTION()
	void OnRep_CurrentTarget();

	/** 처치 연출 (모든 머신): 충돌을 끄고 쓰러뜨린다 */
	UFUNCTION()
	void OnRep_Defeated();

	/** 서버 전용. BossData->Parts대로 부위를 만들어 붙인다 */
	void SpawnParts();
	void CloseWeakPoints();
	void EndStagger();
	bool HasUnbrokenPart() const;

	/** 서버 전용. 살아 있고 페이즈 1이며 체력 비율이 기준 이하인지 */
	bool ShouldEnterPhase2() const;

	/** 서버 전용. 페이즈 2 전환을 모아 두는 곳. 연출과 수치 변화는 기획이 정해지면 여기에 붙인다 */
	void EnterPhase2();

	/** TEMP(Test): 머리 위에 체력·상태, 부위에 부위 체력을 글자로 표시한다 */
	void DrawDebugInfo() const;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UHBBossPatternComponent> PatternComponent;

	/** 이 보스의 AI (BT_Boss_01). AHBBossAIController가 빙의할 때 실행한다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss")
	TObjectPtr<UBehaviorTree> BehaviorTree;

	/**
	 * 수치 에셋. GameMode가 스폰할 때 RushData의 보스 에셋으로 채운다.
	 * 레벨에 직접 놓고 테스트할 때는 블루프린트 기본값으로 넣어 두면 BeginPlay에서 적용된다.
	 * 클라이언트 UI가 DisplayName을 읽을 수 있게 복제한다.
	 */
	UPROPERTY(EditDefaultsOnly, Replicated, BlueprintReadOnly, Category = "Boss")
	TObjectPtr<UHBBossDataAsset> BossData;

	/** 공격 대상 (서버가 정하고 복제). 클라이언트는 보스가 누구를 노리는지 표시할 때 쓴다 */
	UPROPERTY(ReplicatedUsing = OnRep_CurrentTarget, VisibleInstanceOnly, BlueprintReadOnly, Category = "Boss")
	TObjectPtr<AActor> CurrentTarget;

	UPROPERTY(Replicated, VisibleInstanceOnly, Category = "Boss")
	TArray<TObjectPtr<AHBBossPart>> Parts;

	UPROPERTY(ReplicatedUsing = OnRep_Defeated, VisibleInstanceOnly, Category = "Boss")
	bool bDefeated = false;

	/** 그로기 동안 재생할 몽타주. 마지막 구간이 반복되게 만들어 두면 그로기가 끝날 때 멈춘다. 비어 있으면 재생 안 함 */
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Animation")
	TObjectPtr<UAnimMontage> StaggerMontage;

	/** 처치 때 재생할 몽타주 (끝 자세를 유지하도록 Auto Blend Out을 끈다). 비어 있으면 래그돌로 쓰러진다 */
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Animation")
	TObjectPtr<UAnimMontage> DefeatMontage;

	/** 처치 뒤 남아 있는 시간 (초). 그 뒤 액터 삭제 */
	UPROPERTY(EditDefaultsOnly, Category = "Boss", meta = (ClampMin = "0.1"))
	float CorpseLifeSpan = 5.0f;

	/** TEMP(Test): 체력·상태 글자 표시. 보스 UI가 연결되면 끈다 */
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Debug")
	bool bDrawDebugInfo = true;

private:
	/** 서버 전용. InitializeFromData가 이미 불렸는지 */
	bool bInitialized = false;

	FTimerHandle WeakPointTimer;
	FTimerHandle StaggerTimer;
	FTimerHandle DebugInfoTimer;
};
