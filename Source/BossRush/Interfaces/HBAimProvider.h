#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "HBAimProvider.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UHBAimProvider : public UInterface
{
	GENERATED_BODY()
};

/**
 * 조준 정보를 주는 액터 (플레이어 캐릭터).
 * 무기는 소유 액터가 이 인터페이스를 구현하면 조준 상태와 조준점을 읽는다.
 */
class BOSSRUSH_API IHBAimProvider
{
	GENERATED_BODY()

public:
	/** 조준(우클릭) 중인지. 모든 머신에서 읽을 수 있다. */
	virtual bool IsAiming() const = 0;

	/**
	 * 카메라 화면 중앙이 가리키는 지점.
	 * 본인 클라이언트에서만 실제 카메라 기준 값이다. 다른 머신(서버 포함)에서는 시선 방향으로 어림한 값이다.
	 */
	virtual FVector GetAimPoint() const = 0;

	/**
	 * 한 발의 반동을 시점에 더한다. 한 발마다 한 번 부른다.
	 * 카메라는 본인 화면에만 있으므로 본인 클라이언트(리슨 서버는 호스트 본인)에서 불러야 한다. 다른 머신에서 부르면 아무 일도 하지 않는다.
	 * @param Pitch 위로 올라가는 각도(도). +가 위
	 * @param Yaw 좌우 랜덤까지 계산한 각도(도). +가 오른쪽
	 * @param RecoverySpeed 원래 시점으로 돌아오는 속도 (FInterpTo의 InterpSpeed). 0 이하면 돌아오지 않는다
	 */
	virtual void AddRecoil(float Pitch, float Yaw, float RecoverySpeed) = 0;
};
