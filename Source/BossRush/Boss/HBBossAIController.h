#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "HBBossAIController.generated.h"

class AHBBossCharacter;

/**
 * 보스 AI (서버에만 존재). 빙의한 보스의 BehaviorTree를 실행하고 공격 대상을 고른다.
 * 대상 = LifeState Alive인 플레이어 중 가장 가까운 쪽. 다운·사망한 플레이어는 뺀다.
 * 주기적 재선택(AggroSwitchInterval)은 4주차. 지금은 BT 서비스가 부를 때마다 가장 가까운 쪽으로 바꾼다.
 */
UCLASS()
class BOSSRUSH_API AHBBossAIController : public AAIController
{
	GENERATED_BODY()

public:
	AHBBossAIController();

	/** 블랙보드 대상 키 이름 (BB_Boss의 Object 키, Base Class Actor) */
	static const FName TargetActorKeyName;

	/** 가장 가까운 살아 있는 플레이어 폰. 없으면 nullptr */
	APawn* FindNearestAlivePlayer() const;

	/** MaxDistance(cm, 수평) 안의 살아 있는 플레이어 중 무작위 한 명. 없으면 nullptr. 쫓는 대상(CurrentTarget)은 바꾸지 않는다 */
	APawn* FindRandomAlivePlayer(float MaxDistance) const;

	/** 대상을 다시 골라 보스(CurrentTarget, 복제)와 블랙보드에 넣는다. 고른 대상을 돌려준다 */
	AActor* UpdateTarget();

	AHBBossCharacter* GetBoss() const;

protected:
	/** 살아 있는 플레이어 폰을 모은다. 다운·사망·관전은 뺀다 */
	void GetAlivePlayers(TArray<APawn*>& OutPlayers) const;

	virtual void OnPossess(APawn* InPawn) override;
};
