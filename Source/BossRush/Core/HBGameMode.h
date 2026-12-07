#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "HBGameMode.generated.h"

class UHBGameRulesDataAsset;
class UHBRushDataAsset;

/**
 * 게임 규칙 판정 (서버 전용). 러시 단계 전환은 이 클래스만 한다.
 * 블루프린트 BP_HBGameMode에서 GameRules와 RushData 에셋을 지정한다.
 */
UCLASS()
class BOSSRUSH_API AHBGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AHBGameMode();

	virtual void StartPlay() override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;

	/** Hub → Ready. 전원 준비를 풀고 준비 단계로 들어간다. (허브 출격 단말에서 부를 예정) */
	virtual void StartReadyPhase();

	/** Maintenance → Boss. 다음 보스로 넘어간다. (6주차 정비 타이머에서 부를 예정) */
	virtual void StartNextBoss();

	/** 플레이어 체력이 0이 됨. 다운, 출혈 타이머, 다운 횟수 초과 시 사망, 전멸 판정 */
	virtual void HandlePlayerHealthDepleted(AController* Victim);

	/** 소생 완료. 체력 ReviveHealthRatio로 복귀 */
	virtual void RevivePlayer(AController* Target);

	/** 보스 처치. 다음 러시 단계로 전환 */
	virtual void NotifyBossDefeated(AActor* Boss);

	/** 준비 상태가 바뀜. 전원 준비면 카운트다운 시작, 누가 풀면 취소 */
	virtual void NotifyReadyStateChanged(AController* Player);

	const UHBGameRulesDataAsset* GetGameRules() const { return GameRules; }
	const UHBRushDataAsset* GetRushData() const { return RushData; }

protected:
	/** 준비 단계에서 출격 조건(인원, 전원 준비, 에셋)을 다시 판정해 카운트다운을 시작하거나 취소한다. Leaving은 나가는 중이라 빼고 센다. */
	void EvaluateReadyState(const AController* Leaving = nullptr);

	/** 출격 조건 확인. 안 되면 OutReason에 이유를 넣는다. */
	bool CanStartRush(const AController* Leaving, FString& OutReason) const;

	void CancelReadyCountdown(const FString& Reason);
	void OnReadyCountdownFinished();

	/** 모든 플레이어 준비 해제 (서버) */
	void ResetAllReady();

	FTimerHandle ReadyCountdownTimer;

	UPROPERTY(EditDefaultsOnly, Category = "Rush")
	TObjectPtr<UHBGameRulesDataAsset> GameRules;

	UPROPERTY(EditDefaultsOnly, Category = "Rush")
	TObjectPtr<UHBRushDataAsset> RushData;
};
