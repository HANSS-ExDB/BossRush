// Fill out your copyright notice in the Description page of Project Settings.


#include "Player/HBPlayerMovementComponent.h"

#include "GameFramework/Character.h"
#include "Player/HBPlayerCharacter.h"

#pragma region UHBPlayerMovementComponent

float UHBPlayerMovementComponent::GetMaxSpeed() const
{
	const float MaxSpeed = Super::GetMaxSpeed();

	// 공중에서는 속도를 줄이지 않는다. 점프 중 조준했을 때 갑자기 느려지지 않게 한다.
	return (bWantsToAim && IsMovingOnGround() ? MaxSpeed * AimSpeedMultiplier : MaxSpeed);
}

void UHBPlayerMovementComponent::UpdateFromCompressedFlags(uint8 Flags)
{
	Super::UpdateFromCompressedFlags(Flags);

	bWantsToAim = (Flags & FSavedMove_Character::FLAG_Custom_0) != 0;

	// 이 함수는 클라이언트가 이동을 재생할 때도 불린다. 캐릭터 상태는 서버에서만 바꾼다.
	if (CharacterOwner && CharacterOwner->HasAuthority())
	{
		if (AHBPlayerCharacter* PlayerCharacter = Cast<AHBPlayerCharacter>(CharacterOwner))
		{
			PlayerCharacter->SetAiming(bWantsToAim);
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
	// 위치 보정 뒤, 지난 이동을 재생하면 bWantsToAim이 과거 값으로 바뀐다.
	// 엔진은 점프, 웅크리기 같은 기본 값만 되돌리므로, 이 값은 직접 되돌린다.
	const bool bRealWantsToAim = bWantsToAim;
	const bool bResult = Super::ClientUpdatePositionAfterServerUpdate();
	bWantsToAim = bRealWantsToAim;
	return bResult;
}
#pragma endregion

#pragma region FHBSavedMove_Player

void FHBSavedMove_Player::Clear()
{
	Super::Clear();
	bSavedWantsToAim = false;
}

void FHBSavedMove_Player::SetMoveFor(ACharacter* Character, float InDeltaTime, FVector const& NewAccel, FNetworkPredictionData_Client_Character& ClientData)
{
	Super::SetMoveFor(Character, InDeltaTime, NewAccel, ClientData);

	if (const UHBPlayerMovementComponent* Movement = Cast<UHBPlayerMovementComponent>(Character->GetCharacterMovement()))
	{
		bSavedWantsToAim = Movement->WantsToAim();
	}
}

bool FHBSavedMove_Player::CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* Character, float MaxDelta) const
{
	// 조준 여부가 다른 이동은 속도가 다르므로 합치지 않는다.
	if (bSavedWantsToAim != static_cast<const FHBSavedMove_Player*>(NewMove.Get())->bSavedWantsToAim)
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
