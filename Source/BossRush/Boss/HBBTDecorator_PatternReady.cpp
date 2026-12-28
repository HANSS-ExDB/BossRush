#include "Boss/HBBTDecorator_PatternReady.h"
#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "Boss/HBBossCharacter.h"
#include "Boss/HBBossPatternComponent.h"

UHBBTDecorator_PatternReady::UHBBTDecorator_PatternReady()
{
	NodeName = TEXT("HB Pattern Ready");
	// 조건이 시간과 거리로 바뀌므로 추적하는 동안 틱마다 다시 확인한다. 공격 중에는 조건이 false가 되므로 Self 중단은 막는다.
	bNotifyTick = true;
	bAllowAbortNone = true;
	bAllowAbortLowerPri = true;
	bAllowAbortChildNodes = false;
}

bool UHBBTDecorator_PatternReady::CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const
{
	const AAIController* AIController = OwnerComp.GetAIOwner();
	const AHBBossCharacter* Boss = AIController ? Cast<AHBBossCharacter>(AIController->GetPawn()) : nullptr;
	const UHBBossPatternComponent* PatternComponent = Boss ? Boss->GetPatternComponent() : nullptr;
	if (!PatternComponent)
	{
		return false;
	}
	return PatternId.IsNone() ? PatternComponent->HasSelectablePattern() : PatternComponent->CanExecutePattern(PatternId);
}

void UHBBTDecorator_PatternReady::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);
	// Lower Priority 중단: 아래 브랜치(추적)가 실행 중일 때만 틱이 돈다. 조건이 맞으면 이 브랜치로 넘어온다.
	if (FlowAbortMode == EBTFlowAbortMode::LowerPriority)
	{
		ConditionalFlowAbort(OwnerComp, EBTDecoratorAbortRequest::ConditionPassing);
	}
}

FString UHBBTDecorator_PatternReady::GetStaticDescription() const
{
	return FString::Printf(TEXT("패턴 %s 사용 가능"), PatternId.IsNone() ? TEXT("(자동 선택)") : *PatternId.ToString());
}
