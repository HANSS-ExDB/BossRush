#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "HBInteractable.generated.h"

class APawn;

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UHBInteractable : public UInterface
{
	GENERATED_BODY()
};

/**
 * 상호작용 대상 (소생, 보상 상자, 출격 지점).
 * 실행은 AHBPlayerController::Server_Interact를 거치고, 서버가 거리·상태를 다시 확인한 뒤 Interact를 부른다.
 */
class BOSSRUSH_API IHBInteractable
{
	GENERATED_BODY()

public:
	/** 지금 이 플레이어가 상호작용할 수 있는지. 클라이언트(안내 표시)와 서버(재확인) 양쪽에서 부른다. */
	virtual bool CanInteract(const APawn* Interactor) const = 0;

	/** 서버에서만 호출된다. */
	virtual void Interact(APawn* Interactor) = 0;

	/** 서버에서만 호출된다. 홀드형 상호작용(소생)에서 키를 떼면 부른다. 즉시형(보상 상자)은 덮어쓰지 않아도 된다. */
	virtual void StopInteract(APawn* Interactor) {}

	/** 화면에 보여 줄 안내 문구 (예: "소생", "보상 상자 열기") */
	virtual FText GetInteractionText(const APawn* Interactor) const = 0;
};
