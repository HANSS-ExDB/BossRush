#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "HBWeaponHandler.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UHBWeaponHandler : public UInterface
{
	GENERATED_BODY()
};

/**
 * Player가 무기를 조작할 때 쓰는 인터페이스. Combat의 UHBWeaponComponent가 구현한다.
 * 소유 클라이언트의 입력 처리에서 호출한다. 서버 전달은 구현하는 쪽이 맡는다.
 */
class BOSSRUSH_API IHBWeaponHandler
{
	GENERATED_BODY()

public:
	/** 발사 버튼을 눌렀을 때 */
	virtual void StartFire() = 0;

	/** 발사 버튼을 뗐을 때 */
	virtual void StopFire() = 0;

	/** 재장전 요청 */
	virtual void Reload() = 0;

	/** 재장전 중인지. State.Player.Reloading 태그를 읽어 반환한다. */
	virtual bool IsReloading() const = 0;
};
