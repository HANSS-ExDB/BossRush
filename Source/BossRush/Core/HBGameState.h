#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "Types/HBRushTypes.h"
#include "HBGameState.generated.h"

class AHBBossCharacter;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRushPhaseChanged, EHBRushPhase, NewPhase);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCurrentBossChanged, AHBBossCharacter*, NewBoss);

/** 러시 진행 상태를 모든 클라이언트에 복제한다. Setter는 AHBGameMode만 부른다. */
UCLASS()
class BOSSRUSH_API AHBGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** 서버 전용. 단계와 이번 단계가 끝나는 서버 시간(타이머가 없으면 0)을 바꾼다. */
	void SetRushPhase(EHBRushPhase NewPhase, float NewPhaseEndServerTime = 0.0f);

	/** 서버 전용 */
	void SetCurrentBossIndex(int32 NewIndex);

	/** 서버 전용. 러시를 시작할 때 새 ID를 만든다 (보상 중복 저장 방지). */
	void SetRushId(const FGuid& NewRushId);

	/** 서버 전용. Result로 바꾸기 전에 넣는다 (true 성공, false 실패). */
	void SetRushCleared(bool bNewRushCleared);

	UFUNCTION(BlueprintPure, Category = "Rush")
	EHBRushPhase GetRushPhase() const { return RushPhase; }

	UFUNCTION(BlueprintPure, Category = "Rush")
	int32 GetCurrentBossIndex() const { return CurrentBossIndex; }

	/** 단계 타이머 끝 시간. 남은 시간 = 이 값 - GetServerWorldTimeSeconds() */
	UFUNCTION(BlueprintPure, Category = "Rush")
	float GetPhaseEndServerTime() const { return PhaseEndServerTime; }

	UFUNCTION(BlueprintPure, Category = "Rush")
	FGuid GetRushId() const { return RushId; }

	/** Result 단계에서 성공(true)인지 실패(false)인지. 출격 때 false로 초기화 */
	UFUNCTION(BlueprintPure, Category = "Rush")
	bool IsRushCleared() const { return bRushCleared; }

	UPROPERTY(BlueprintAssignable, Category = "Rush")
	FOnRushPhaseChanged OnRushPhaseChanged;

	/** 서버 전용. 보스 스폰·처치·러시 종료 때 GameMode가 부른다 */
	void SetCurrentBoss(AHBBossCharacter* NewBoss);

	/** 지금 싸우는 보스. 없으면 nullptr (보스 단계 밖, 처치 뒤, 클라이언트에 보스 액터가 아직 안 옴) */
	UFUNCTION(BlueprintPure, Category = "Rush")
	AHBBossCharacter* GetCurrentBoss() const { return CurrentBoss; }

	/**
	 * 현재 보스가 바뀜 (모든 머신). UI는 여기서 보스 체력바를 바인딩·해제한다.
	 * 클라이언트에서는 보스 액터가 GameState보다 늦게 도착하면 nullptr로 한 번, 도착한 뒤 보스로 한 번 더 불릴 수 있다.
	 */
	UPROPERTY(BlueprintAssignable, Category = "Rush")
	FOnCurrentBossChanged OnCurrentBossChanged;

protected:
	UFUNCTION()
	void OnRep_RushPhase();

	UFUNCTION()
	void OnRep_CurrentBoss();

	UPROPERTY(ReplicatedUsing = OnRep_CurrentBoss, VisibleInstanceOnly, Category = "Rush")
	TObjectPtr<AHBBossCharacter> CurrentBoss;

	UPROPERTY(ReplicatedUsing = OnRep_RushPhase, VisibleInstanceOnly, Category = "Rush")
	EHBRushPhase RushPhase = EHBRushPhase::Hub;

	UPROPERTY(Replicated, VisibleInstanceOnly, Category = "Rush")
	int32 CurrentBossIndex = 0;

	UPROPERTY(Replicated, VisibleInstanceOnly, Category = "Rush")
	float PhaseEndServerTime = 0.0f;

	UPROPERTY(Replicated, VisibleInstanceOnly, Category = "Rush")
	FGuid RushId;

	UPROPERTY(Replicated, VisibleInstanceOnly, Category = "Rush")
	bool bRushCleared = false;
};
