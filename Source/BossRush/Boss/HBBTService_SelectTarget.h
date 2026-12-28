#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTService.h"
#include "HBBTService_SelectTarget.generated.h"

/**
 * BT 서비스 "HB Select Target". Interval마다 AHBBossAIController::UpdateTarget을 불러
 * 가장 가까운 살아 있는 플레이어를 블랙보드 TargetActor와 보스 CurrentTarget에 넣는다.
 * 루트 Selector에 붙인다. 브랜치가 처음 켜질 때도 한 번 바로 고른다.
 */
UCLASS(meta = (DisplayName = "HB Select Target"))
class BOSSRUSH_API UHBBTService_SelectTarget : public UBTService
{
	GENERATED_BODY()

public:
	UHBBTService_SelectTarget();

protected:
	virtual void OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	virtual FString GetStaticDescription() const override;

	void SelectTarget(UBehaviorTreeComponent& OwnerComp) const;
};
