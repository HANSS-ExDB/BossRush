#include "Core/HBPlayerState.h"
#include "Net/UnrealNetwork.h"

void AHBPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AHBPlayerState, bIsReady);
	DOREPLIFETIME(AHBPlayerState, LifeState);
	DOREPLIFETIME(AHBPlayerState, BleedOutEndServerTime);
}

void AHBPlayerState::SetIsReady(bool bNewIsReady)
{
	if (!HasAuthority())
	{
		return;
	}

	bIsReady = bNewIsReady;
	OnRep_IsReady();
}

void AHBPlayerState::SetLifeState(EHBPlayerLifeState NewState, float NewBleedOutEndServerTime)
{
	if (!HasAuthority())
	{
		return;
	}

	BleedOutEndServerTime = NewBleedOutEndServerTime;
	LifeState = NewState;
	OnRep_LifeState();
}

void AHBPlayerState::SetDownCount(int32 NewDownCount)
{
	if (HasAuthority())
	{
		DownCount = FMath::Max(NewDownCount, 0);
	}
}

void AHBPlayerState::OnRep_IsReady()
{
	OnReadyStateChanged.Broadcast(this, bIsReady);
}

void AHBPlayerState::OnRep_LifeState()
{
	OnLifeStateChanged.Broadcast(this, LifeState);
}
