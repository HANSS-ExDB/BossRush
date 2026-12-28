#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTDecorator.h"
#include "HBBTDecorator_PatternReady.generated.h"

/**
 * BT 데코레이터 "HB Pattern Ready". 지금 쓸 수 있는 패턴이 있을 때만 통과한다 (거리, 쿨타임, 공격 간격).
 * PatternId를 적으면 그 패턴의 쿨타임만 확인한다.
 * Observer Aborts를 Lower Priority로 두면, 쫓아가는 도중에도 쓸 수 있는 패턴이 생기는 즉시 공격으로 넘어간다.
 */
UCLASS(meta = (DisplayName = "HB Pattern Ready"))
class BOSSRUSH_API UHBBTDecorator_PatternReady : public UBTDecorator
{
	GENERATED_BODY()

public:
	UHBBTDecorator_PatternReady();

	/** 비워 두면(None) 자동 선택. 같은 브랜치의 HB Execute Pattern과 맞춘다 */
	UPROPERTY(EditAnywhere, Category = "Pattern")
	FName PatternId;

protected:
	virtual bool CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const override;
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	virtual FString GetStaticDescription() const override;
};
