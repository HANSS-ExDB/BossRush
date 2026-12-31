// Fill out your copyright notice in the Description page of Project Settings.


#include "Player/HBPlayerAnimInstance.h"

#include "GameFramework/CharacterMovementComponent.h"
#include "Player/HBPlayerCharacter.h"

// ABP_HBPlayer의 전신 자세 스테이트 머신과 상태 이름. 에디터에서 이름을 바꾸면 여기도 바꿔야 한다.
static const FName FullBodyMachineName(TEXT("FullBody"));
static const FName NormalStateName(TEXT("Normal"));
static const FName ProneStateName(TEXT("Prone"));
static const FName ReviveExitStateName(TEXT("ReviveExit"));

void UHBPlayerAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	CacheOwnerReferences();
}

void UHBPlayerAnimInstance::CacheOwnerReferences()
{
	// 애님 블루프린트 편집기 미리보기에서는 주인이 캐릭터가 아니라 nullptr이 된다.
	Character = Cast<AHBPlayerCharacter>(TryGetPawnOwner());
	Movement = IsValid(Character) ? Character->GetCharacterMovement() : nullptr;
}

bool UHBPlayerAnimInstance::IsFullBodyActionPlaying()
{
	const int32 MachineIndex = GetStateMachineIndex(FullBodyMachineName);
	if (MachineIndex == INDEX_NONE || !IsValid(Character))
	{
		return false;
	}

	// 움직여도 되는 상태는 다운이면 Prone(기어가기), 아니면 Normal과 ReviveExit이다. 나머지는 모두 동작 중이다.
	// ReviveExit을 막지 않는 이유: 소생이 끝나거나 취소되면 소생하던 사람이 바로 움직일 수 있어야 한다.
	// 태그는 캐릭터에서 바로 읽는다. 태그가 바뀌고 애님 상태가 따라오기 전의 한 프레임도 막기 위해서다.
	const FName StateName = GetCurrentStateName(MachineIndex);
	if (Character->IsDowned())
	{
		return StateName != ProneStateName;
	}
	return StateName != NormalStateName && StateName != ReviveExitStateName;
}

void UHBPlayerAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	// 초기화 때 캐릭터가 아직 없었을 수 있다 (빙의 전 등). 그때는 다시 찾는다.
	if (!IsValid(Character) || !IsValid(Movement))
	{
		CacheOwnerReferences();
		if (!IsValid(Character) || !IsValid(Movement))
		{
			return;
		}
	}

	// 이동 속도: 위아래(Z)는 빼고 수평 속도만 본다. 점프·낙하 속도가 걷기 속도에 섞이지 않게 한다.
	const FVector Velocity = Character->GetVelocity();
	const FVector GroundVelocity(Velocity.X, Velocity.Y, 0.0f);
	GroundSpeed = GroundVelocity.Size();

	// 이동 방향: 월드 기준 속도를 캐릭터 기준으로 돌린 뒤 그 방향의 Yaw를 읽는다.
	// UKismetAnimationLibrary::CalculateDirection과 같은 값이다 (그 함수는 AnimGraphRuntime 모듈이 필요해서 직접 계산한다).
	// 거의 멈춰 있으면 방향이 흔들리므로 0으로 둔다.
	constexpr float MinSpeedForDirection = 1.0f;
	Direction = (GroundSpeed > MinSpeedForDirection)
		? Character->GetActorRotation().UnrotateVector(GroundVelocity).Rotation().Yaw
		: 0.0f;

	bIsAiming = Character->IsAiming();
	bIsSprinting = Character->IsSprinting();
	bIsInFireStance = Character->IsInFireStance();
	bIsFalling = Movement->IsFalling();
	bIsDowned = Character->IsDowned();
	bIsReviving = Character->IsReviving();

	// 시선 방향(GetBaseAimRotation)과 몸 방향의 차이.
	// - 본인과 서버: 컨트롤러 회전 (카메라 방향)
	// - 다른 사람 화면: Pitch는 엔진이 복제하는 RemoteViewPitch, Yaw는 몸 방향 그대로라 AimYaw는 0
	// GetNormalized()로 -180 ~ 180 범위로 맞춘다 (복제된 Pitch는 0 ~ 360으로 온다).
	const FRotator AimDelta = (Character->GetBaseAimRotation() - Character->GetActorRotation()).GetNormalized();
	AimPitch = AimDelta.Pitch;
	AimYaw = AimDelta.Yaw;
}
