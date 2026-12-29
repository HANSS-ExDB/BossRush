#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "HBBTTask_ExecutePattern.generated.h"

/**
 * BT 태스크 "HB Execute Pattern". 패턴을 골라(SelectPattern) 실행하고 끝날 때까지 기다린다. PatternId를 적으면 그 패턴만 쓴다.
 * 시작하지 못하면(실행 중, 쿨타임, 행 없음) 바로 Failed. 중단되면 패턴을 판정 없이 취소한다.
 */
UCLASS(meta = (DisplayName = "HB Execute Pattern"))
class BOSSRUSH_API UHBBTTask_ExecutePattern : public UBTTaskNode
{
	GENERATED_BODY()

public:
	UHBBTTask_ExecutePattern();

	/** 비워 두면(None) 자동 선택. 특정 패턴만 쓰려면 패턴 표(DT_BossPattern_xx)의 Row Name */
	UPROPERTY(EditAnywhere, Category = "Pattern")
	FName PatternId;

protected:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual FString GetStaticDescription() const override;
};
