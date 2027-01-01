// Fill out your copyright notice in the Description page of Project Settings.


#include "Player/HBPlayerMovementComponent.h"

#include "GameFramework/Character.h"
#include "Player/HBPlayerCharacter.h"

#pragma region UHBPlayerMovementComponent

void UHBPlayerMovementComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	// 질주 여부는 이번 이동을 기록(SetMoveFor)하고 계산하기 전에 정한다. 그래야 기록과 실제 속도가 같다.
	// 이동 입력은 Super에서 소비되므로 그 전에 읽어야 한다.
	if (AHBPlayerCharacter* PlayerCharacter = Cast<AHBPlayerCharacter>(CharacterOwner))
	{
		if (PlayerCharacter->IsLocallyControlled())
		{
			PlayerCharacter->UpdateSprint();
		}
	}

	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

float UHBPlayerMovementComponent::GetMaxSpeed() const
{
	const float MaxSpeed = Super::GetMaxSpeed();

	// 다운 속도는 조준·질주보다 먼저 본다. 다운은 서버가 정해 태그로 복제하므로 이동 플래그에 싣지 않는다.
	// 태그가 도착하기 전까지는 클라이언트가 더 빨라, 다운되는 순간 위치 보정이 한 번 생길 수 있다.
	const AHBPlayerCharacter* PlayerCharacter = Cast<AHBPlayerCharacter>(CharacterOwner);
	if (PlayerCharacter && PlayerCharacter->IsDowned() && IsMovingOnGround())
	{
		// 감속 등으로 원래 속도가 더 낮으면 그 값을 따른다. 다운됐다고 빨라지지 않게 한다.
		return FMath::Min(MaxSpeed, DownedCrawlSpeed);
	}

	// 질주하다 점프하면 공중에서도 질주 속도를 유지한다. 조준과 질주는 함께 켜지지 않는다.
	if (bWantsToSprint && (IsMovingOnGround() || IsFalling()))
	{
		return MaxSpeed * SprintSpeedMultiplier;
	}

	// 공중에서는 속도를 줄이지 않는다. 점프 중 조준했을 때 갑자기 느려지지 않게 한다.
	return (bWantsToAim && IsMovingOnGround() ? MaxSpeed * AimSpeedMultiplier : MaxSpeed);
}

void UHBPlayerMovementComponent::UpdateFromCompressedFlags(uint8 Flags)
{
	Super::UpdateFromCompressedFlags(Flags);

	bWantsToAim = (Flags & FSavedMove_Character::FLAG_Custom_0) != 0;
	bWantsFireStance = (Flags & FSavedMove_Character::FLAG_Custom_2) != 0;

	// 정상 클라이언트는 질주를 조준·사격 자세와 함께 보내지 않는다. 함께 오면 서버가 질주를 끈다.
	bWantsToSprint = (Flags & FSavedMove_Character::FLAG_Custom_1) != 0 && !bWantsToAim && !bWantsFireStance;

	// 이 함수는 클라이언트가 이동을 재생할 때도 불린다. 캐릭터 상태는 서버에서만 바꾼다.
	if (CharacterOwner && CharacterOwner->HasAuthority())
	{
		if (AHBPlayerCharacter* PlayerCharacter = Cast<AHBPlayerCharacter>(CharacterOwner))
		{
			PlayerCharacter->SetAiming(bWantsToAim);
			PlayerCharacter->SetFireStance(bWantsFireStance);
			PlayerCharacter->SetSprinting(bWantsToSprint);
		}
	}
}

FNetworkPredictionData_Client* UHBPlayerMovementComponent::GetPredictionData_Client() const
{
	if (!ClientPredictionData)
	{
		UHBPlayerMovementComponent* MutableThis = const_cast<UHBPlayerMovementComponent*>(this);
		MutableThis->ClientPredictionData = new FHBNetworkPredictionData_Client_Player(*this);
	}
	return ClientPredictionData;
}

bool UHBPlayerMovementComponent::ClientUpdatePositionAfterServerUpdate()
{
	// 위치 보정 뒤, 지난 이동을 재생하면 bWantsToAim, bWantsToSprint, bWantsFireStance가 과거 값으로 바뀐다.
	// 엔진은 점프, 웅크리기 같은 기본 값만 되돌리므로, 이 값은 직접 되돌린다.
	const bool bRealWantsToAim = bWantsToAim;
	const bool bRealWantsToSprint = bWantsToSprint;
	const bool bRealWantsFireStance = bWantsFireStance;
	const bool bResult = Super::ClientUpdatePositionAfterServerUpdate();
	bWantsToAim = bRealWantsToAim;
	bWantsToSprint = bRealWantsToSprint;
	bWantsFireStance = bRealWantsFireStance;
	return bResult;
}
#pragma endregion

#pragma region FHBSavedMove_Player

void FHBSavedMove_Player::Clear()
{
	Super::Clear();
	bSavedWantsToAim = false;
	bSavedWantsToSprint = false;
	bSavedWantsFireStance = false;
}

void FHBSavedMove_Player::SetMoveFor(ACharacter* Character, float InDeltaTime, FVector const& NewAccel, FNetworkPredictionData_Client_Character& ClientData)
{
	Super::SetMoveFor(Character, InDeltaTime, NewAccel, ClientData);

	if (const UHBPlayerMovementComponent* Movement = Cast<UHBPlayerMovementComponent>(Character->GetCharacterMovement()))
	{
		bSavedWantsToAim = Movement->WantsToAim();
		bSavedWantsToSprint = Movement->WantsToSprint();
		bSavedWantsFireStance = Movement->WantsFireStance();
	}
}

bool FHBSavedMove_Player::CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* Character, float MaxDelta) const
{
	// 조준·질주 여부가 다르면 속도가, 사격 자세 여부가 다르면 몸 회전이 다르므로 합치지 않는다.
	const FHBSavedMove_Player* NewPlayerMove = static_cast<const FHBSavedMove_Player*>(NewMove.Get());
	if (bSavedWantsToAim != NewPlayerMove->bSavedWantsToAim
		|| bSavedWantsToSprint != NewPlayerMove->bSavedWantsToSprint
		|| bSavedWantsFireStance != NewPlayerMove->bSavedWantsFireStance)
	{
		return false;
	}
	return Super::CanCombineWith(NewMove, Character, MaxDelta);
}

uint8 FHBSavedMove_Player::GetCompressedFlags() const
{
	uint8 Flags = Super::GetCompressedFlags();
	if (bSavedWantsToAim)
	{
		Flags |= FLAG_Custom_0;
	}
	if (bSavedWantsToSprint)
	{
		Flags |= FLAG_Custom_1;
	}
	if (bSavedWantsFireStance)
	{
		Flags |= FLAG_Custom_2;
	}
	return Flags;
}
#pragma endregion

#pragma region FHBNetworkPredictionData_Client_Player

FHBNetworkPredictionData_Client_Player::FHBNetworkPredictionData_Client_Player(const UCharacterMovementComponent& ClientMovement)
	:Super(ClientMovement)
{
}

FSavedMovePtr FHBNetworkPredictionData_Client_Player::AllocateNewMove()
{
	return FSavedMovePtr(new FHBSavedMove_Player);
}
#pragma endregion
