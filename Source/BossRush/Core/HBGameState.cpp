#include "Core/HBGameState.h"
#include "Net/UnrealNetwork.h"

void AHBGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AHBGameState, RushPhase);
	DOREPLIFETIME(AHBGameState, CurrentBossIndex);
	DOREPLIFETIME(AHBGameState, PhaseEndServerTime);
	DOREPLIFETIME(AHBGameState, RushId);
}

void AHBGameState::SetRushPhase(EHBRushPhase NewPhase, float NewPhaseEndServerTime)
{
	if (!HasAuthority())
	{
		return;
	}

	PhaseEndServerTime = NewPhaseEndServerTime;
	RushPhase = NewPhase;
	OnRep_RushPhase();
}

void AHBGameState::SetCurrentBossIndex(int32 NewIndex)
{
	if (HasAuthority())
	{
		CurrentBossIndex = NewIndex;
	}
}

void AHBGameState::SetRushId(const FGuid& NewRushId)
{
	if (HasAuthority())
	{
		RushId = NewRushId;
	}
}

void AHBGameState::OnRep_RushPhase()
{
	OnRushPhaseChanged.Broadcast(RushPhase);
}
