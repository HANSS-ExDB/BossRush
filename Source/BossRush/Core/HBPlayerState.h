#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "Types/HBRushTypes.h"
#include "HBPlayerState.generated.h"

class AHBPlayerState;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnLifeStateChanged, AHBPlayerState*, PlayerState, EHBPlayerLifeState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnReadyStateChanged, AHBPlayerState*, PlayerState, bool, bIsReady);

/** 플레이어별 러시 상태 (준비, 생존). Setter는 서버(GameMode, PlayerController RPC)에서만 부른다. */
UCLASS()
class BOSSRUSH_API AHBPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** 서버 전용 */
	void SetIsReady(bool bNewIsReady);

	/** 서버 전용. 다운이면 출혈 끝 서버 시간을 같이 넣는다. */
	void SetLifeState(EHBPlayerLifeState NewState, float NewBleedOutEndServerTime = 0.0f);

	/** 서버 전용. 보스전마다 0으로 초기화한다. */
	void SetDownCount(int32 NewDownCount);

	UFUNCTION(BlueprintPure, Category = "Rush")
	bool IsReady() const { return bIsReady; }

	UFUNCTION(BlueprintPure, Category = "Rush")
	EHBPlayerLifeState GetLifeState() const { return LifeState; }

	/** 남은 출혈 시간 = 이 값 - GetServerWorldTimeSeconds() */
	UFUNCTION(BlueprintPure, Category = "Rush")
	float GetBleedOutEndServerTime() const { return BleedOutEndServerTime; }

	/** 서버에만 정확한 값이 있다. */
	int32 GetDownCount() const { return DownCount; }

	UPROPERTY(BlueprintAssignable, Category = "Rush")
	FOnLifeStateChanged OnLifeStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "Rush")
	FOnReadyStateChanged OnReadyStateChanged;

protected:
	UFUNCTION()
	void OnRep_IsReady();

	UFUNCTION()
	void OnRep_LifeState();

	UPROPERTY(ReplicatedUsing = OnRep_IsReady, VisibleInstanceOnly, Category = "Rush")
	bool bIsReady = false;

	UPROPERTY(ReplicatedUsing = OnRep_LifeState, VisibleInstanceOnly, Category = "Rush")
	EHBPlayerLifeState LifeState = EHBPlayerLifeState::Alive;

	UPROPERTY(Replicated, VisibleInstanceOnly, Category = "Rush")
	float BleedOutEndServerTime = 0.0f;

	/** 이번 보스전 다운 횟수 (서버 전용, 복제 안 함) */
	UPROPERTY(VisibleInstanceOnly, Category = "Rush")
	int32 DownCount = 0;
};
