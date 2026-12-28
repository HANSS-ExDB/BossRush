#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "HBBossAnimInstance.generated.h"

/**
 * 보스 애님 블루프린트의 부모. 그래프에서 쓸 값만 계산하고, 공격·그로기·처치 동작은 몽타주(DefaultSlot)로 재생한다.
 */
UCLASS()
class BOSSRUSH_API UHBBossAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

protected:
	/** 수평 이동 속도 (cm/s). 이동 블렌드 스페이스의 입력 */
	UPROPERTY(BlueprintReadOnly, Category = "Boss")
	float Speed = 0.0f;
};
