#include "Core/HBGameState.h"
#include "BossRush.h"
#include "Boss/HBBossCharacter.h"
#include "Core/HBGameRulesDataAsset.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "UnrealEngine.h"

void AHBGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AHBGameState, RushPhase);
	DOREPLIFETIME(AHBGameState, CurrentBossIndex);
	DOREPLIFETIME(AHBGameState, PhaseEndServerTime);
	DOREPLIFETIME(AHBGameState, RushId);
	DOREPLIFETIME(AHBGameState, bRushCleared);
	DOREPLIFETIME(AHBGameState, CurrentBoss);
	DOREPLIFETIME(AHBGameState, GameRules);
}

void AHBGameState::SetGameRules(UHBGameRulesDataAsset* NewGameRules)
{
	if (HasAuthority())
	{
		GameRules = NewGameRules;
	}
}

void AHBGameState::SetCurrentBoss(AHBBossCharacter* NewBoss)
{
	if (!HasAuthority() || CurrentBoss == NewBoss)
	{
		return;
	}
	CurrentBoss = NewBoss;
	OnRep_CurrentBoss();
}

void AHBGameState::OnRep_CurrentBoss()
{
	UE_LOG(LogHBRush, Log, TEXT("[%s] 현재 보스 → %s"), *GetDebugStringForWorld(GetWorld()), *GetNameSafe(CurrentBoss));
	OnCurrentBossChanged.Broadcast(CurrentBoss);
}

void AHBGameState::SetRushPhase(EHBRushPhase NewPhase, float NewPhaseEndServerTime)
{
	if (!HasAuthority())
	{
		return;
	}

	const bool bPhaseChanged = RushPhase != NewPhase;
	PhaseEndServerTime = NewPhaseEndServerTime;
	RushPhase = NewPhase;

	// 같은 단계 안에서 끝 시간만 바뀔 때(카운트다운 시작·취소)는 클라이언트 OnRep도 불리지 않으므로 호스트도 부르지 않는다.
	if (bPhaseChanged)
	{
		OnRep_RushPhase();
	}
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

void AHBGameState::SetRushCleared(bool bNewRushCleared)
{
	if (HasAuthority())
	{
		bRushCleared = bNewRushCleared;
	}
}

void AHBGameState::OnRep_RushPhase()
{
	UE_LOG(LogHBRush, Log, TEXT("[%s] 러시 단계 → %s (BossIndex %d, RushId %s, Cleared %d)"),
		*GetDebugStringForWorld(GetWorld()), *UEnum::GetValueAsString(RushPhase), CurrentBossIndex, *RushId.ToString(), bRushCleared ? 1 : 0);

	OnRushPhaseChanged.Broadcast(RushPhase);
}
