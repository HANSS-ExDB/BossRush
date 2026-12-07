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
	UPROPERTY(EditDefaultsOnly, Category = "Rush")
	TObjectPtr<UHBGameRulesDataAsset> GameRules;

	UPROPERTY(EditDefaultsOnly, Category = "Rush")
	TObjectPtr<UHBRushDataAsset> RushData;
};
