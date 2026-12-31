// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HBPlayerMovementComponent.generated.h"

/**
 * 플레이어 이동, 조준·질주 상태를 이동 예측(Saved Move)에 실어, 클라이언트와 서버가 같은 속도로 계산하게 한다.
 * 단순히 MaxSpeed값만 바꾼다면, 네트워크 지연시 클라이언트와 서버의 속도가 달라질 수 있기 때문이다.
 */
UCLASS()
class BOSSRUSH_API UHBPlayerMovementComponent : public UCharacterMovementComponent
{
	GENERATED_BODY()
	
public:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual float GetMaxSpeed() const override;
	virtual void UpdateFromCompressedFlags(uint8 Flags) override;
	virtual FNetworkPredictionData_Client* GetPredictionData_Client() const override;

	void SetWantsToAim(bool bNewWantsToAim) { bWantsToAim = bNewWantsToAim; }
	bool WantsToAim() const { return bWantsToAim; }

	// 사격 자세 (사격 중 + 키를 뗀 뒤 유지 시간). 속도는 바꾸지 않고 몸 방향만 바꾼다.
	void SetWantsFireStance(bool bNewWantsFireStance) { bWantsFireStance = bNewWantsFireStance; }
	bool WantsFireStance() const { return bWantsFireStance; }

	// 지금 질주하고 있는지. 키를 눌렀는지(캐릭터의 bSprintRequested)가 아니라, 조건까지 확인한 결과이다.
	void SetWantsToSprint(bool bNewWantsToSprint) { bWantsToSprint = bNewWantsToSprint; }
	bool WantsToSprint() const { return bWantsToSprint; }

	// 조준 중 이동속도 배율. 캐릭터가 DA_Player_Default의 ADSSpeedMultiplier로 채운다.
	float AimSpeedMultiplier = 1.0f;

	// 질주 중 이동속도 배율. 캐릭터가 DA_Player_Default의 SprintSpeed / WalkSpeed로 채운다.
	// 속도 대신 배율을 쓰면 감속이나 능력치로 기본 속도가 바뀌어도 질주 속도가 함께 바뀐다.
	float SprintSpeedMultiplier = 1.0f;

	// 다운 중 기어가는 속도 (cm/s). 1은 임시 초기값이고, 캐릭터가 DA_Player_Default의 DownedCrawlSpeed로 채운다.
	float DownedCrawlSpeed = 1.0f;

protected:
	virtual bool ClientUpdatePositionAfterServerUpdate() override;

private:
	bool bWantsToAim = false;
	bool bWantsToSprint = false;
	bool bWantsFireStance = false;

};

// 이동 한 번의 기록. 조준, 질주, 사격 자세 여부를 함께 저장한다.
// 이동 플래그 번호: FLAG_Custom_0 조준, FLAG_Custom_1 질주, FLAG_Custom_2 사격 자세
// 이동 위치와 조준 여부를 Server, Client가 값, 상태를 비교하기 위한 클래스이다.
class FHBSavedMove_Player : public FSavedMove_Character
{
	using Super = FSavedMove_Character;

public:
	virtual void Clear() override;
	virtual void SetMoveFor(ACharacter* Character, float InDeltaTime, FVector const& NewAccel, FNetworkPredictionData_Client_Character& ClientData) override;
	virtual bool CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* Character, float MaxDelta) const override;
	virtual uint8 GetCompressedFlags() const override;

private:
	bool bSavedWantsToAim = false;
	bool bSavedWantsToSprint = false;
	bool bSavedWantsFireStance = false;
};

// 위의 기록을 쓰게 하는 예측 데이터
class FHBNetworkPredictionData_Client_Player : public FNetworkPredictionData_Client_Character
{
	using Super = FNetworkPredictionData_Client_Character;

public:
	explicit FHBNetworkPredictionData_Client_Player(const UCharacterMovementComponent& ClientMovement);

	virtual FSavedMovePtr AllocateNewMove() override;
};
