#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "HBPlayerController.generated.h"

/** 클라이언트가 시작하는 Core 행동(준비, 상호작용)을 서버로 보낸다. 서버는 받은 요청을 다시 확인한다. */
UCLASS()
class BOSSRUSH_API AHBPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	/** 출격 준비 토글 (로컬에서 호출) */
	UFUNCTION(BlueprintCallable, Category = "Rush")
	void SetReady(bool bNewIsReady);

	/** 상호작용 요청 (로컬에서 호출). Target은 IHBInteractable을 구현한 액터 */
	UFUNCTION(BlueprintCallable, Category = "Interact")
	void RequestInteract(AActor* Target);

	/** 상호작용 중지 요청 (로컬에서 호출). 홀드형(소생)에서 키를 뗄 때 */
	UFUNCTION(BlueprintCallable, Category = "Interact")
	void RequestStopInteract();

	// TEMP(Test): 1주차 단계 전환 테스트용 콘솔 명령. 커밋 전에 지울지 확인한다.
	/** HBReady 1 / HBReady 0 */
	UFUNCTION(Exec)
	void HBReady(bool bNewIsReady);

	/** 호스트 전용. Hub → Ready */
	UFUNCTION(Exec)
	void HBStartReady();

	/** 호스트 전용. 보스 처치 알림 */
	UFUNCTION(Exec)
	void HBBossDefeated();

	/** 호스트 전용. Maintenance → Boss */
	UFUNCTION(Exec)
	void HBNextBoss();

	// TEMP(Test): 2주차 소생 테스트용. Player 파트가 IA_Interact를 RequestInteract/RequestStopInteract에 연결하면 지운다.
	/** 가장 가까운 상호작용 대상(다운된 동료)에 RequestInteract. 거리는 서버가 확인 */
	UFUNCTION(Exec)
	void HBInteract();

	/** RequestStopInteract */
	UFUNCTION(Exec)
	void HBStopInteract();

protected:
	UFUNCTION(Server, Reliable)
	void Server_SetReady(bool bNewIsReady);

	UFUNCTION(Server, Reliable)
	void Server_Interact(AActor* Target);

	UFUNCTION(Server, Reliable)
	void Server_StopInteract();

	/** 서버 전용. 지금 상호작용 중인 대상 (홀드를 멈출 때 쓴다) */
	TWeakObjectPtr<AActor> CurrentInteractTarget;
};
