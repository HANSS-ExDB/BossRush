// Fill out your copyright notice in the Description page of Project Settings.


#include "Player/HBPlayerMovementComponent.h"

#include "GameFramework/Character.h"
#include "Player/HBPlayerCharacter.h"
#include "Types/HBGameplayTags.h"

#pragma region UHBPlayerMovementComponent

float UHBPlayerMovementComponent::GetMaxSpeed() const
{
	const float MaxSpeed = Super::GetMaxSpeed();

	// 다운 중에는 기어간다. 맞고 날아가는 중에는 속도를 바꾸지 않는다.
	if (IsDowned() && IsMovingOnGround())
	{
		return FMath::Min(MaxSpeed, DownedCrawlSpeed);
	}

	// 공중에서는 속도를 줄이지 않는다. 점프 중 조준했을 때 갑자기 느려지지 않게 한다.
	return (bWantsToAim && IsMovingOnGround() ? MaxSpeed * AimSpeedMultiplier : MaxSpeed);
}

bool UHBPlayerMovementComponent::CanAttemptJump() const
{
	return !IsDowned() && Super::CanAttemptJump();
}

bool UHBPlayerMovementComponent::IsDowned() const
{
	const AHBCharacterBase* Character = Cast<AHBCharacterBase>(CharacterOwner);
	return Character && Character->HasStateTag(HBGameplayTags::State_Player_Downed);
}

void UHBPlayerMovementComponent::UpdateFromCompressedFlags(uint8 Flags)
{
	Super::UpdateFromCompressedFlags(Flags);

	bWantsToAim = (Flags & FSavedMove_Character::FLAG_Custom_0) != 0;
	bWantsFireStance = (Flags & FSavedMove_Character::FLAG_Custom_2) != 0;

	// 이 함수는 클라이언트가 이동을 재생할 때도 불린다. 캐릭터 상태는 서버에서만 바꾼다.
	if (CharacterOwner && CharacterOwner->HasAuthority())
	{
		if (AHBPlayerCharacter* PlayerCharacter = Cast<AHBPlayerCharacter>(CharacterOwner))
		{
			PlayerCharacter->SetAiming(bWantsToAim);
			PlayerCharacter->SetFireStance(bWantsFireStance);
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
	// 위치 보정 뒤, 지난 이동을 재생하면 bWantsToAim, bWantsFireStance가 과거 값으로 바뀐다.
	// 엔진은 점프, 웅크리기 같은 기본 값만 되돌리므로, 이 값은 직접 되돌린다.
	const bool bRealWantsToAim = bWantsToAim;
	const bool bRealWantsFireStance = bWantsFireStance;
	const bool bResult = Super::ClientUpdatePositionAfterServerUpdate();
	bWantsToAim = bRealWantsToAim;
	bWantsFireStance = bRealWantsFireStance;
	return bResult;
}
#pragma endregion

#pragma region FHBSavedMove_Player

void FHBSavedMove_Player::Clear()
{
	Super::Clear();
	bSavedWantsToAim = false;
	bSavedWantsFireStance = false;
}

void FHBSavedMove_Player::SetMoveFor(ACharacter* Character, float InDeltaTime, FVector const& NewAccel, FNetworkPredictionData_Client_Character& ClientData)
{
	Super::SetMoveFor(Character, InDeltaTime, NewAccel, ClientData);

	if (const UHBPlayerMovementComponent* Movement = Cast<UHBPlayerMovementComponent>(Character->GetCharacterMovement()))
	{
		bSavedWantsToAim = Movement->WantsToAim();
		bSavedWantsFireStance = Movement->WantsFireStance();
	}
}

bool FHBSavedMove_Player::CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* Character, float MaxDelta) const
{
	// 조준 여부가 다르면 속도가, 사격 자세 여부가 다르면 몸 회전이 다르므로 합치지 않는다.
	const FHBSavedMove_Player* NewPlayerMove = static_cast<const FHBSavedMove_Player*>(NewMove.Get());
	if (bSavedWantsToAim != NewPlayerMove->bSavedWantsToAim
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
