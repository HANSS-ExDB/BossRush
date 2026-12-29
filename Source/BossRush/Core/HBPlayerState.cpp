#include "Core/HBPlayerState.h"
#include "BossRush.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"
#include "UnrealEngine.h"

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
	// PlayerState는 기본 복제가 초당 1회라 최대 약 1초 늦게 도착한다. 소생 대상 찾기와 파티 UI가 바로 알 수 있게 즉시 보낸다.
	ForceNetUpdate();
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
	UE_LOG(LogHBRush, Log, TEXT("[%s] 생존 상태: %s → %s"), *GetDebugStringForWorld(GetWorld()), *GetPlayerName(), *UEnum::GetValueAsString(LifeState));
	OnLifeStateChanged.Broadcast(this, LifeState);
}
