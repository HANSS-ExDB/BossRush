#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "HBGameMode.generated.h"

class AHBBossCharacter;
class AHBPlayerState;
class UHBGameRulesDataAsset;
class UHBRushDataAsset;

/** 진행 중인 소생 한 건 (서버 전용). 소생자 한 명은 한 명만, 대상 한 명은 한 명에게만 소생받는다. */
struct FHBActiveRevive
{
	TWeakObjectPtr<AController> Reviver;
	TWeakObjectPtr<AController> Target;
	FTimerHandle FinishTimer;
};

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

	/** 플레이어가 피해를 받음 (AHBCharacterBase::ApplyDamage). 그 사람이 소생 중이면 취소 */
	virtual void NotifyPlayerDamaged(AController* Player);

	/** 소생 시작 (대상 AHBCharacterBase::Interact). 상태·거리·중복을 다시 확인하고, ReviveDuration 뒤 RevivePlayer */
	virtual bool StartRevive(AController* Reviver, AController* Target);

	/** Reviver가 진행 중인 소생을 취소한다. 없으면 아무 일도 안 함 */
	virtual void StopRevive(AController* Reviver, const FString& Reason);

	/** 두 액터가 상호작용 거리(MaxInteractDistance × InteractDistanceTolerance) 안인지. GameRules가 없으면 false */
	bool IsWithinInteractDistance(const AActor* A, const AActor* B) const;

	/** 서버가 클라이언트 요청을 재확인할 때 상호작용 거리에 주는 여유 (네트워크 지연 대비) */
	static constexpr float InteractDistanceTolerance = 1.2f;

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

	/** 모든 플레이어 다운 횟수 0 (보스전 시작마다) */
	void ResetAllDownCounts();

	/**
	 * 보스 단계에 들어갈 때 RushData->Bosses[CurrentBossIndex]의 BossClass를 스폰하고 GameState 현재 보스로 둔다.
	 * 위치는 태그 BossSpawnTag를 가진 액터(레벨의 Target Point). 없으면 스폰하지 않고 경고.
	 */
	void SpawnCurrentBoss();

	/** 현재 보스를 GameState에서 빼고 잠시 뒤 삭제한다 (러시 실패, 다음 보스 스폰 전, 테스트 명령) */
	void DespawnCurrentBoss();

	/** 보스 스폰 위치 액터의 태그. 아레나 레벨에 이 태그를 단 Target Point를 하나 둔다 */
	UPROPERTY(EditDefaultsOnly, Category = "Rush")
	FName BossSpawnTag = TEXT("BossSpawn");

	/** 사망 처리: 출혈·소생 정리, LifeState Dead, 폰 정리, 관전 전환, 전멸 확인 */
	void KillPlayer(AHBPlayerState* Victim, const FString& Reason);

	/** 출혈 타이머 끝. 아직 Downed일 때만 사망 */
	void OnBleedOut(TWeakObjectPtr<AHBPlayerState> Victim);

	void ClearBleedOutTimer(AHBPlayerState* Player);

	/** Boss 단계에서 남은 플레이어 전원이 다운·사망이면 러시 실패 → Result. Leaving은 나가는 중이라 빼고 센다. */
	void CheckRushWipe(const AController* Leaving = nullptr);

	/** 출혈·소생 타이머 전부 해제 (Result로 갈 때) */
	void ClearAllDownTimers();

	/** 소생 하나를 끝낸다 (타이머 해제, 소생자 Reviving 태그 해제, 목록에서 제거). Reason이 비어 있지 않으면 취소 로그 */
	void EndReviveAt(int32 Index, const FString& Reason);

	/** Player가 소생자나 대상인 소생을 모두 취소 */
	void CancelRevivesInvolving(const AController* Player, const FString& Reason);

	/** 소생이 아직 유효한지 (둘 다 있음, 소생자 Alive, 대상 Downed, 거리 안) */
	bool IsReviveStillValid(const FHBActiveRevive& Revive, FString& OutReason) const;

	/** 소생 거리·상태 주기 확인 (ReviveCheckInterval마다) */
	void CheckActiveRevives();

	void OnReviveFinished(TWeakObjectPtr<AController> Reviver);

	int32 FindReviveIndexByReviver(const AController* Reviver) const;

	FTimerHandle ReadyCountdownTimer;

	/** 다운된 플레이어별 출혈 타이머 */
	TMap<TWeakObjectPtr<AHBPlayerState>, FTimerHandle> BleedOutTimers;

	TArray<FHBActiveRevive> ActiveRevives;

	/** 소생이 하나라도 있으면 도는 확인 타이머 */
	FTimerHandle ReviveCheckTimer;

	static constexpr float ReviveCheckInterval = 0.2f;

	UPROPERTY(EditDefaultsOnly, Category = "Rush")
	TObjectPtr<UHBGameRulesDataAsset> GameRules;

	UPROPERTY(EditDefaultsOnly, Category = "Rush")
	TObjectPtr<UHBRushDataAsset> RushData;
};
