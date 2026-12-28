#include "Boss/HBBTService_SelectTarget.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "Boss/HBBossAIController.h"

UHBBTService_SelectTarget::UHBBTService_SelectTarget()
{
	NodeName = TEXT("HB Select Target");
	Interval = 0.5f;
	RandomDeviation = 0.0f;
	bNotifyBecomeRelevant = true;
	bNotifyTick = true;
}

void UHBBTService_SelectTarget::OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::OnBecomeRelevant(OwnerComp, NodeMemory);
	SelectTarget(OwnerComp);
}

void UHBBTService_SelectTarget::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);
	SelectTarget(OwnerComp);
}

void UHBBTService_SelectTarget::SelectTarget(UBehaviorTreeComponent& OwnerComp) const
{
	if (AHBBossAIController* BossController = Cast<AHBBossAIController>(OwnerComp.GetAIOwner()))
	{
		BossController->UpdateTarget();
	}
}

FString UHBBTService_SelectTarget::GetStaticDescription() const
{
	return FString::Printf(TEXT("가장 가까운 살아 있는 플레이어 → %s\n%s"),
		*AHBBossAIController::TargetActorKeyName.ToString(), *Super::GetStaticDescription());
}
