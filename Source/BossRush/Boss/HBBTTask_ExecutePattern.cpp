#include "Boss/HBBTTask_ExecutePattern.h"
#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "Boss/HBBossCharacter.h"
#include "Boss/HBBossPatternComponent.h"

namespace
{
	UHBBossPatternComponent* GetPatternComponent(const UBehaviorTreeComponent& OwnerComp)
	{
		const AAIController* AIController = OwnerComp.GetAIOwner();
		const AHBBossCharacter* Boss = AIController ? Cast<AHBBossCharacter>(AIController->GetPawn()) : nullptr;
		return Boss ? Boss->GetPatternComponent() : nullptr;
	}
}

UHBBTTask_ExecutePattern::UHBBTTask_ExecutePattern()
{
	NodeName = TEXT("HB Execute Pattern");
	// 패턴이 끝났는지 매 틱 확인한다. 노드 인스턴스를 만들지 않으므로 상태는 패턴 컴포넌트에서만 읽는다.
	bNotifyTick = true;
}

EBTNodeResult::Type UHBBTTask_ExecutePattern::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	UHBBossPatternComponent* PatternComponent = GetPatternComponent(OwnerComp);
	if (!PatternComponent || !PatternComponent->ExecutePattern(PatternId.IsNone() ? PatternComponent->SelectPattern() : PatternId))
	{
		return EBTNodeResult::Failed;
	}

	// 예고 동안 제자리에 선다 (공격 범위는 예고 시작 때 고정).
	if (AAIController* AIController = OwnerComp.GetAIOwner())
	{
		AIController->StopMovement();
	}
	return EBTNodeResult::InProgress;
}

void UHBBTTask_ExecutePattern::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	const UHBBossPatternComponent* PatternComponent = GetPatternComponent(OwnerComp);
	if (!PatternComponent || !PatternComponent->IsExecuting())
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
	}
}

EBTNodeResult::Type UHBBTTask_ExecutePattern::AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	if (UHBBossPatternComponent* PatternComponent = GetPatternComponent(OwnerComp))
	{
		PatternComponent->CancelPattern();
	}
	return EBTNodeResult::Aborted;
}

FString UHBBTTask_ExecutePattern::GetStaticDescription() const
{
	return FString::Printf(TEXT("패턴: %s"), PatternId.IsNone() ? TEXT("자동 선택") : *PatternId.ToString());
}
