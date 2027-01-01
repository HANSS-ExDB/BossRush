// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "HBPlayerAnimInstance.generated.h"

class AHBPlayerCharacter;
class UCharacterMovementComponent;

/**
 * 플레이어 애님 블루프린트(ABP_HBPlayer)의 부모 클래스.
 * 매 프레임 캐릭터와 이동 컴포넌트를 읽어 아래 값을 채운다. 애님 그래프는 이 값만 읽는다.
 * 모든 머신(서버, 본인, 다른 사람 화면)에서 각자 계산한다. 따로 복제하는 값은 없다.
 */
UCLASS()
class BOSSRUSH_API UHBPlayerAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	// 애님 인스턴스가 처음 만들어질 때 한 번. 캐릭터와 이동 컴포넌트를 찾아 둔다.
	virtual void NativeInitializeAnimation() override;

	// 매 프레임. 아래 값을 갱신한다.
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

	// 엎드리기, 일어나기처럼 움직이면 안 되는 전신 동작을 재생 중인지. 소생을 끝내는 동작은 움직여도 되므로 뺀다.
	// 시간 값을 따로 두지 않고 애님 그래프의 현재 상태를 읽으므로, 동작 길이나 재생 속도를 바꿔도 맞는다.
	bool IsFullBodyActionPlaying();

protected:
	// 수평 이동 속도 (cm/s). 평상시 0 ~ 450, 질주 중 0 ~ 650, 조준 중 0 ~ 270, 다운 중 0 ~ 120.
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Locomotion")
	float GroundSpeed = 0.0f;

	// 캐릭터가 보는 방향 기준 이동 방향 (도). 앞 0, 오른쪽 90, 왼쪽 -90, 뒤 ±180. 멈춰 있으면 0.
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Locomotion")
	float Direction = 0.0f;

	// 조준 중인지. 캐릭터 IsAiming() (상태 태그 State.Player.Aiming).
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Locomotion")
	bool bIsAiming = false;

	// 질주 중인지. 캐릭터 IsSprinting() (상태 태그 State.Player.Sprinting).
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Locomotion")
	bool bIsSprinting = false;

	// 사격 자세인지. 캐릭터 IsInFireStance() (상태 태그 State.Player.FireStance). 조준하지 않고 쏠 때 옆·뒤로 뛰는 동작을 고르는 데 쓴다.
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Locomotion")
	bool bIsInFireStance = false;

	// 공중에 있는지 (점프, 낙하).
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Locomotion")
	bool bIsFalling = false;

	// 다운 상태인지. 캐릭터 IsDowned() (상태 태그 State.Player.Downed). 엎드린 전신 자세를 고르는 데 쓴다.
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "State")
	bool bIsDowned = false;

	// 동료를 소생하는 중인지. 캐릭터 IsReviving() (상태 태그 State.Player.Reviving). 소생하는 전신 자세를 고르는 데 쓴다.
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "State")
	bool bIsReviving = false;

	// 시선과 몸 방향의 위아래 차이 (도). 위 +, 아래 -. 에임 오프셋에서 쓴다.
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Aim")
	float AimPitch = 0.0f;

	// 시선과 몸 방향의 좌우 차이 (도). 오른쪽 +, 왼쪽 -. 에임 오프셋에서 쓴다.
	// 다른 사람 화면에서는 엔진이 좌우 시선을 복제하지 않아 항상 0이다.
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Aim")
	float AimYaw = 0.0f;

private:
	// 이 애님을 쓰는 캐릭터와 이동 컴포넌트를 찾아 저장한다.
	void CacheOwnerReferences();

	// 이 애님을 쓰는 캐릭터. 에디터 미리보기에서는 없다.
	UPROPERTY(Transient)
	TObjectPtr<AHBPlayerCharacter> Character;

	UPROPERTY(Transient)
	TObjectPtr<UCharacterMovementComponent> Movement;
};
