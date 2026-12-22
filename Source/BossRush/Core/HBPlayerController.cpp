#include "Core/HBPlayerController.h"
#include "BossRush.h"
#include "Core/HBGameMode.h"
#include "Core/HBGameState.h"
#include "Core/HBPlayerState.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Interfaces/HBInteractable.h"

void AHBPlayerController::SetReady(bool bNewIsReady)
{
	Server_SetReady(bNewIsReady);
}

void AHBPlayerController::RequestInteract(AActor* Target)
{
	Server_Interact(Target);
}

void AHBPlayerController::RequestStopInteract()
{
	Server_StopInteract();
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
	AHBGameMode* HBGameMode = GetWorld()->GetAuthGameMode<AHBGameMode>();
	APawn* MyPawn = GetPawn();
	IHBInteractable* Interactable = Cast<IHBInteractable>(Target);
	if (!HBGameMode || !MyPawn || !Interactable)
	{
		UE_LOG(LogHBRush, Log, TEXT("상호작용 거부: 폰 없음 또는 대상이 IHBInteractable이 아님 (%s)"), *GetNameSafe(Target));
		return;
	}

	// 서버 재검증: 클라이언트가 보낸 대상·거리는 믿지 않는다.
	if (!HBGameMode->IsWithinInteractDistance(MyPawn, Target))
	{
		UE_LOG(LogHBRush, Log, TEXT("상호작용 거부: 거리 초과 (%s, %.0f cm)"), *GetNameSafe(Target), FVector::Dist(MyPawn->GetActorLocation(), Target->GetActorLocation()));
		return;
	}
	if (!Interactable->CanInteract(MyPawn))
	{
		UE_LOG(LogHBRush, Log, TEXT("상호작용 거부: 지금 상호작용할 수 없음 (%s)"), *GetNameSafe(Target));
		return;
	}

	// 이전 홀드가 남아 있으면 먼저 멈춘다.
	Server_StopInteract_Implementation();

	CurrentInteractTarget = Target;
	Interactable->Interact(MyPawn);
}

void AHBPlayerController::Server_StopInteract_Implementation()
{
	AActor* Target = CurrentInteractTarget.Get();
	CurrentInteractTarget.Reset();

	if (IHBInteractable* Interactable = Cast<IHBInteractable>(Target))
	{
		if (APawn* MyPawn = GetPawn())
		{
			Interactable->StopInteract(MyPawn);
		}
	}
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

// ---- TEMP(Test): 2주차 소생 테스트용. Player 파트가 IA_Interact를 연결하면 지운다. ----

void AHBPlayerController::HBInteract()
{
	const APawn* MyPawn = GetPawn();
	if (!MyPawn)
	{
		UE_LOG(LogHBRush, Warning, TEXT("HBInteract: 폰 없음"));
		return;
	}

	// 클라이언트에서 보이는 액터 중 지금 상호작용할 수 있는 가장 가까운 것. 거리는 서버가 다시 확인한다.
	AActor* Nearest = nullptr;
	double NearestDistSq = TNumericLimits<double>::Max();
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		const IHBInteractable* Interactable = Cast<IHBInteractable>(*It);
		if (!Interactable || *It == MyPawn || !Interactable->CanInteract(MyPawn))
		{
			continue;
		}
		const double DistSq = FVector::DistSquared(MyPawn->GetActorLocation(), It->GetActorLocation());
		if (DistSq < NearestDistSq)
		{
			NearestDistSq = DistSq;
			Nearest = *It;
		}
	}

	if (!Nearest)
	{
		UE_LOG(LogHBRush, Warning, TEXT("HBInteract: 상호작용할 대상 없음"));
		return;
	}
	UE_LOG(LogHBRush, Log, TEXT("HBInteract: %s (%.0f cm)"), *Nearest->GetName(), FMath::Sqrt(NearestDistSq));
	RequestInteract(Nearest);
}

void AHBPlayerController::HBStopInteract()
{
	RequestStopInteract();
}
