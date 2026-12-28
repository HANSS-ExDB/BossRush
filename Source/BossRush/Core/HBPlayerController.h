#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Types/HBCombatTypes.h"
#include "HBPlayerController.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnHitConfirmed, EHBHitZone, HitZone, bool, bIsKill);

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

	/**
	 * 내가 준 피해가 실제로 들어갔을 때 (히트마커용). 쏜 플레이어의 화면에서만 불린다.
	 * HitZone은 무기가 판정한 부위가 아니라 피해 계산에 쓴 최종 부위, bIsKill은 이 피해로 대상의 체력이 0이 됐는지.
	 */
	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FOnHitConfirmed OnHitConfirmed;

	/**
	 * 서버 전용. UHBHealthComponent가 이 플레이어의 피해를 적용한 뒤 부른다.
	 * 한 발이 피해를 여러 번 줄 수 있어(보스 + 약점 부위 + 파괴 추가 피해, 샷건 펠릿) 바로 보내지 않고 다음 틱에 하나로 모아 보낸다.
	 */
	void NotifyDamageDealt(EHBHitZone HitZone, bool bIsKill);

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

	// TEMP(Test): 3주차 보스 처치 테스트용. Combat 무기가 보스를 맞힐 수 있게 되면 지운다.
	/** 호스트 전용. 현재 보스(없으면 레벨의 첫 보스)에 피해. 예: HBDamageBoss 500 */
	UFUNCTION(Exec)
	void HBDamageBoss(float Amount);

	/** 호스트 전용. 약점을 Seconds초 동안 연다. 예: HBExposeBoss 10 */
	UFUNCTION(Exec)
	void HBExposeBoss(float Seconds);

	/** 호스트 전용. 보스가 이 패턴만 쓰게 한다 (Slam, Sweep, Charge, Leap). 되돌리기: HBBossPattern None */
	UFUNCTION(Exec)
	void HBBossPattern(FName PatternId);

	/** 호스트 전용. 빈손이면 소총을 주고, 모두 준비시켜 출격 (보스 테스트용) */
	UFUNCTION(Exec)
	void HBBossTest();

protected:
	UFUNCTION(Server, Reliable)
	void Server_SetReady(bool bNewIsReady);

	UFUNCTION(Server, Reliable)
	void Server_Interact(AActor* Target);

	UFUNCTION(Server, Reliable)
	void Server_StopInteract();

	/** 놓쳐도 게임에 영향이 없는 화면 표시라 Unreliable */
	UFUNCTION(Client, Unreliable)
	void Client_HitConfirmed(EHBHitZone HitZone, bool bIsKill);

	/** 서버 전용. 모아 둔 명중 결과를 쏜 플레이어에게 보낸다 */
	void FlushHitConfirm();

	/** 서버 전용. 지금 상호작용 중인 대상 (홀드를 멈출 때 쓴다) */
	TWeakObjectPtr<AActor> CurrentInteractTarget;

private:
	/** 서버 전용. 다음 틱에 보낼 명중 결과. 부위는 가장 좋은 것 하나만 남긴다 */
	bool bHitConfirmPending = false;
	EHBHitZone PendingHitZone = EHBHitZone::Body;
	bool bPendingKill = false;
};
