#include "Core/HBPlayerController.h"
#include "BossRush.h"
#include "Core/HBGameMode.h"
#include "Core/HBGameState.h"
#include "Core/HBPlayerState.h"
#include "Engine/World.h"

void AHBPlayerController::SetReady(bool bNewIsReady)
{
	Server_SetReady(bNewIsReady);
}

void AHBPlayerController::RequestInteract(AActor* Target)
{
	Server_Interact(Target);
}

void AHBPlayerController::Server_SetReady_Implementation(bool bNewIsReady)
{
	AHBGameMode* HBGameMode = GetWorld()->GetAuthGameMode<AHBGameMode>();
	const AHBGameState* HBGameState = GetWorld()->GetGameState<AHBGameState>();
	AHBPlayerState* HBPlayerState = GetPlayerState<AHBPlayerState>();
	if (!HBGameMode || !HBGameState || !HBPlayerState)
	{
		return;
	}

	// 서버 재검증: 준비 단계에서, 살아 있는 플레이어만, 실제로 값이 바뀔 때만
	if (HBGameState->GetRushPhase() != EHBRushPhase::Ready)
	{
		UE_LOG(LogHBRush, Verbose, TEXT("준비 요청 무시: 현재 단계 %s"), *UEnum::GetValueAsString(HBGameState->GetRushPhase()));
		return;
	}
	if (HBPlayerState->GetLifeState() != EHBPlayerLifeState::Alive || HBPlayerState->IsReady() == bNewIsReady)
	{
		return;
	}

	HBPlayerState->SetIsReady(bNewIsReady);
	HBGameMode->NotifyReadyStateChanged(this);
}

void AHBPlayerController::Server_Interact_Implementation(AActor* Target)
{
	// TODO(Core): IHBInteractable 구현 여부, 거리(MaxInteractDistance × 1.2), CanInteract 재확인 후 Interact
}

// ---- TEMP(Test): 1주차 단계 전환 테스트용. 커밋 전에 지울지 확인한다. ----

void AHBPlayerController::HBReady(bool bNewIsReady)
{
	SetReady(bNewIsReady);
}

void AHBPlayerController::HBStartReady()
{
	if (AHBGameMode* HBGameMode = GetWorld()->GetAuthGameMode<AHBGameMode>())
	{
		HBGameMode->StartReadyPhase();
	}
	else
	{
		UE_LOG(LogHBRush, Warning, TEXT("HBStartReady: 호스트에서만 쓸 수 있음"));
	}
}

void AHBPlayerController::HBBossDefeated()
{
	if (AHBGameMode* HBGameMode = GetWorld()->GetAuthGameMode<AHBGameMode>())
	{
		HBGameMode->NotifyBossDefeated(nullptr);
	}
	else
	{
		UE_LOG(LogHBRush, Warning, TEXT("HBBossDefeated: 호스트에서만 쓸 수 있음"));
	}
}

void AHBPlayerController::HBNextBoss()
{
	if (AHBGameMode* HBGameMode = GetWorld()->GetAuthGameMode<AHBGameMode>())
	{
		HBGameMode->StartNextBoss();
	}
	else
	{
		UE_LOG(LogHBRush, Warning, TEXT("HBNextBoss: 호스트에서만 쓸 수 있음"));
	}
}
