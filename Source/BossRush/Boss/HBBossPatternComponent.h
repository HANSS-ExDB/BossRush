#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Boss/HBBossPatternRow.h"
#include "Engine/NetSerialization.h"
#include "HBBossPatternComponent.generated.h"

class AHBBossCharacter;
class UDecalComponent;
class UMaterialInstanceDynamic;

/** 예고 한 번의 정보. 서버가 정해서 모든 화면에 보낸다. 반지름·각도 같은 고정값은 패턴 표에서 읽는다 */
USTRUCT(BlueprintType)
struct BOSSRUSH_API FHBBossTelegraph
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Telegraph")
	FName PatternId;

	/** 범위의 중심. Charge는 출발 지점 */
	UPROPERTY(BlueprintReadOnly, Category = "Telegraph")
	FVector_NetQuantize Center = FVector::ZeroVector;

	/** 부채꼴과 돌진의 방향 (수평) */
	UPROPERTY(BlueprintReadOnly, Category = "Telegraph")
	FVector_NetQuantizeNormal Direction = FVector::ForwardVector;

	/** Charge가 달릴 거리 (cm). 다른 패턴은 0 */
	UPROPERTY(BlueprintReadOnly, Category = "Telegraph")
	float Length = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Telegraph")
	float Duration = 0.0f;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBossPatternTelegraph, const FHBBossTelegraph&, Telegraph, const FHBBossPatternRow&, Pattern);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBossPatternHit, FName, PatternId, FVector, Center);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBossPatternFinished, FName, PatternId, bool, bCompleted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnBossPatternCanceled, FName, PatternId);

/**
 * 보스 패턴 선택과 실행 (명세 4.4 ExecutePattern). 주인은 AHBBossCharacter, 패턴 표는 주인의 BossData->PatternTable.
 * 선택 (서버): SelectPattern이 거리·쿨타임·강한 공격 간격을 통과한 패턴 중 하나를 비중대로 뽑는다.
 * 실행 (서버): ExecutePattern → [도약] → 예고(Multicast) → [돌진] → 판정(IHBDamageable::ApplyDamage) → 후딜 → 끝.
 * 예고 시작부터 판정(돌진이 끝날 때)까지 주인에게 State.Boss.Attacking 태그를 켠다.
 */
UCLASS(ClassGroup = (BossRush), meta = (BlueprintSpawnableComponent))
class BOSSRUSH_API UHBBossPatternComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHBBossPatternComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** 서버 전용. 지금 쓸 패턴을 고른다. 쓸 수 있는 패턴이 없으면 None */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Boss|Pattern")
	FName SelectPattern() const;

	/** 서버 전용. SelectPattern이 고를 패턴이 하나라도 있는지 (BT 조건용) */
	bool HasSelectablePattern() const;

	/** 서버 전용. 패턴을 시작한다. 이미 실행 중이거나, 쿨타임이거나, 행이 없으면 false */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Boss|Pattern")
	bool ExecutePattern(FName PatternId);

	/** 서버 전용. 실행 중인 패턴을 멈춘다 (BT 중단, 그로기, 보스 처치) */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Boss|Pattern")
	void CancelPattern();

	/** 서버 기준. 지금 이 패턴을 시작할 수 있는지 (실행 중·그로기 아님, 쿨타임 끝, 행 있음). 거리와 공격 간격은 보지 않는다 */
	UFUNCTION(BlueprintPure, Category = "Boss|Pattern")
	bool CanExecutePattern(FName PatternId) const;

	UFUNCTION(BlueprintPure, Category = "Boss|Pattern")
	bool IsExecuting() const { return Stage != EStage::None; }

	/** TEMP(Test): 서버 전용. 이 패턴만 쓰게 한다 (쿨타임·비중·최소 거리 무시). None이면 원래대로 */
	void SetForcedPattern(FName PatternId);

	/** 패턴 행. 표나 행이 없으면 nullptr (모든 머신, BossData가 복제되므로 클라이언트에서도 읽힌다) */
	const FHBBossPatternRow* FindPatternRow(FName PatternId) const;

	/** 예고 시작 (모든 머신). 예고 UI·이펙트는 여기에 바인딩한다 */
	UPROPERTY(BlueprintAssignable, Category = "Boss|Pattern")
	FOnBossPatternTelegraph OnPatternTelegraph;

	/** 공격 순간 (모든 머신). Area·Leap은 판정 때, Charge는 플레이어를 들이받을 때마다. 타격 이펙트·소리용 */
	UPROPERTY(BlueprintAssignable, Category = "Boss|Pattern")
	FOnBossPatternHit OnPatternHit;

	/** 패턴 끝 (서버 전용). bCompleted false = 취소 */
	UPROPERTY(BlueprintAssignable, Category = "Boss|Pattern")
	FOnBossPatternFinished OnPatternFinished;

	/** 도중에 취소됨 (모든 머신, 그로기·처치). 예고 UI·이펙트를 바로 끈다 */
	UPROPERTY(BlueprintAssignable, Category = "Boss|Pattern")
	FOnBossPatternCanceled OnPatternTelegraphCanceled;

protected:
	enum class EStage : uint8 { None, Telegraph, Charge, Leap, Recovery };

	/** 쓸 수 있는 패턴 ID를 모은다. 다른 후보가 있으면 직전 패턴은 뺀다 */
	void GetSelectablePatterns(TArray<FName>& OutPatternIds) const;

	/** Direction으로 막히지 않고 갈 수 있는 거리. 최대 MaxDistance (내비메시 기준) */
	float GetClearDistance(const FVector& Direction, float MaxDistance) const;

	/** 대상 쪽 수평 방향. 대상이 없으면 보스 정면 */
	FVector GetDirectionToTarget() const;

	/** 정해진 범위(Current)로 예고를 시작한다. TelegraphTime 뒤에 EndTelegraph */
	void BeginTelegraph(const FHBBossPatternRow& Row);

	/** Leap 1: 웅크린 뒤 뛰어오르는 순간 (서버 타이머) */
	void BeginLeap();

	/** Leap 2: 꼭대기. 살아 있는 플레이어 중 무작위로 대상을 정하고 그 자리에 예고를 시작한다 (서버 타이머) */
	void AimLeap();

	/** Area: 때리기 직전 앞으로 튀어 나가는 순간 (서버 타이머, LungeDistance > 0일 때) */
	void BeginLunge();

	/** 예고 끝 (서버 타이머) → Charge면 돌진 시작, 아니면 판정 */
	void EndTelegraph();

	/** Area·Leap 판정 */
	void PerformHit();

	void TickCharge(float DeltaTime);
	void TickLunge(float DeltaTime);
	void TickLeap(float DeltaTime);

	/** 몸 중심이 예고 범위 안에 있는지. 예고선보다 HitInset만큼 안쪽으로 줄여서 본다 (높이는 보지 않는다) */
	bool IsInsideHitArea(const FVector& Location, const FHBBossPatternRow& Row) const;

	/** 플레이어 한 명에게 피해와 밀어내기를 준다. 때릴 수 없는 대상이면 false */
	bool HitPlayer(AActor* Target, const FHBBossPatternRow& Row, const FVector& KnockbackOrigin);

	/** 공격이 끝나 후딜에 들어간다. 쿨타임을 걸고 약점을 연다 */
	void BeginRecovery();

	/** 패턴을 끝내고 상태를 정리한다 (서버) */
	void FinishPattern(bool bCompleted);

	/** 돌진·도약·튀어 나가기 때문에 바꾼 이동 값을 되돌린다 (서버) */
	void RestoreMovement();

	/** 패턴 몽타주를 재생한다. TimeToHit초 뒤가 때리는 순간이 되도록 속도를 맞춘다 */
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayMontage(FName PatternId, float TimeToHit);

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayTelegraph(const FHBBossTelegraph& Telegraph);

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayHit(FName PatternId, FVector_NetQuantize Center);

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_CancelTelegraph(FName PatternId);

	/** 돌진·도약 동안 보스 캡슐이 플레이어를 지나가게 한다. 클라이언트의 이동 예측도 맞도록 모든 머신에서 바꾼다 */
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_SetPassThroughPlayers(bool bPassThrough);

	/** 보스 캡슐이 다시 플레이어를 막게 한다 (각 머신) */
	void BlockPlayers();

	/** 바닥 예고 데칼을 깐다 (각 머신) */
	void ShowTelegraphDecal(const FHBBossTelegraph& Telegraph, const FHBBossPatternRow& Row);
	/** 예고 시간에 맞춰 빨간색을 채운다. 매 프레임 */
	void UpdateTelegraphDecal();
	void HideTelegraphDecal();

	AHBBossCharacter* GetBoss() const;

	// 아래는 서버 전용
	EStage Stage = EStage::None;

	/** 실행 중인 패턴의 예고 정보 (범위는 예고 시작 때 고정된다) */
	FHBBossTelegraph Current;

	/** 패턴별 다시 쓸 수 있는 시각 (World TimeSeconds) */
	TMap<FName, float> NextAvailableTime;
	float NextPatternTime = 0.0f;
	float NextStrongPatternTime = 0.0f;
	FName LastPatternId;
	FName ForcedPatternId;

	float ChargeTravelled = 0.0f;
	float ChargeElapsed = 0.0f;
	FVector ChargeLastLocation = FVector::ZeroVector;
	/** 이번 돌진에 이미 맞은 플레이어 */
	TSet<TWeakObjectPtr<AActor>> ChargeHitActors;

	float LungeLength = 0.0f;
	float LungeSpeed = 0.0f;
	FVector LungeStart = FVector::ZeroVector;

	/** 뛰어오른 자리 (캡슐 중심) */
	FVector LeapStart = FVector::ZeroVector;
	float LeapHeight = 0.0f;
	float LeapStartTime = 0.0f;
	/** 대상을 정한 시각. 아직 올라가는 중이면 0보다 작다 */
	float LeapAimTime = -1.0f;

	/** 이동 값을 바꿔 둔 상태인지 (RestoreMovement가 되돌린다) */
	bool bMovementChanged = false;

	FTimerHandle StageTimer;
	/** 예고 도중 튀어 나가기 시작하는 순간 (Area) */
	FTimerHandle MoveTimer;

	/** 각 머신. 돌진·도약 뒤 캡슐 충돌을 되돌리는 타이머 */
	FTimerHandle BlockPlayersTimer;

	// 바닥 예고 데칼 (각 머신)
	UPROPERTY(Transient)
	TObjectPtr<UDecalComponent> TelegraphDecal;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> TelegraphDecalMaterial;
	FTimerHandle DecalTimer;
	float DecalStartTime = 0.0f;
	/** 다 차오를 때까지 (초) */
	float DecalFillTime = 0.0f;
	/** 이 시간이 지나면 지운다 (초) */
	float DecalLifeTime = 0.0f;
};
