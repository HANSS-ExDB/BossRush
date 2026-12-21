#include "Core/HBGameMode.h"
#include "BossRush.h"
#include "Core/HBGameRulesDataAsset.h"
#include "Core/HBGameState.h"
#include "Core/HBPlayerController.h"
#include "Core/HBPlayerState.h"
#include "Rush/HBRushDataAsset.h"
#include "TimerManager.h"

AHBGameMode::AHBGameMode()
{
	GameStateClass = AHBGameState::StaticClass();
	PlayerStateClass = AHBPlayerState::StaticClass();
	PlayerControllerClass = AHBPlayerController::StaticClass();
	// DefaultPawnClass는 Player 파트의 캐릭터 블루프린트를 BP_HBGameMode에서 지정한다.
}

void AHBGameMode::StartPlay()
{
	Super::StartPlay();

	if (!GameRules)
	{
		UE_LOG(LogHBRush, Warning, TEXT("%s: GameRules가 비어 있음. 출격할 수 없음 (BP_HBGameMode에서 DA_GameRules 지정)"), *GetName());
	}
	if (!RushData)
	{
		UE_LOG(LogHBRush, Warning, TEXT("%s: RushData가 비어 있음. 출격할 수 없음 (BP_HBGameMode에서 DA_Rush 지정)"), *GetName());
	}
}

void AHBGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	// 카운트다운 중에 준비 안 한 사람이 들어오면 취소된다.
	EvaluateReadyState();
}

void AHBGameMode::Logout(AController* Exiting)
{
	Super::Logout(Exiting);

	// 이 시점에는 나가는 사람의 PlayerState가 아직 PlayerArray에 있으므로 빼고 센다.
	EvaluateReadyState(Exiting);
}

void AHBGameMode::StartReadyPhase()
{
	AHBGameState* HBGameState = GetGameState<AHBGameState>();
	if (!HBGameState)
	{
		return;
	}
	if (HBGameState->GetRushPhase() != EHBRushPhase::Hub)
	{
		UE_LOG(LogHBRush, Warning, TEXT("StartReadyPhase 무시: 현재 단계가 Hub가 아님 (%s)"), *UEnum::GetValueAsString(HBGameState->GetRushPhase()));
		return;
	}

	ResetAllReady();
	HBGameState->SetRushPhase(EHBRushPhase::Ready);
}

void AHBGameMode::StartNextBoss()
{
	AHBGameState* HBGameState = GetGameState<AHBGameState>();
	if (!HBGameState || !RushData)
	{
		return;
	}
	if (HBGameState->GetRushPhase() != EHBRushPhase::Maintenance)
	{
		UE_LOG(LogHBRush, Warning, TEXT("StartNextBoss 무시: 현재 단계가 Maintenance가 아님 (%s)"), *UEnum::GetValueAsString(HBGameState->GetRushPhase()));
		return;
	}

	const int32 NextIndex = HBGameState->GetCurrentBossIndex() + 1;
	if (!RushData->Bosses.IsValidIndex(NextIndex))
	{
		UE_LOG(LogHBRush, Warning, TEXT("StartNextBoss 무시: 다음 보스 없음 (Index %d, 보스 수 %d)"), NextIndex, RushData->Bosses.Num());
		return;
	}

	// TODO(Core 2주차): 보스전마다 DownCount 0으로 초기화
	HBGameState->SetCurrentBossIndex(NextIndex);
	HBGameState->SetRushPhase(EHBRushPhase::Boss);
}

void AHBGameMode::HandlePlayerHealthDepleted(AController* Victim)
{
	// TODO(Core): 다운 처리 (LifeState, BleedOutEndServerTime, DownCount), MaxDownsPerBoss 초과 시 사망, 전멸 시 러시 실패
}

void AHBGameMode::RevivePlayer(AController* Target)
{
	// TODO(Core): LifeState Alive, 체력 ReviveHealthRatio
}

void AHBGameMode::NotifyBossDefeated(AActor* Boss)
{
	AHBGameState* HBGameState = GetGameState<AHBGameState>();
	if (!HBGameState)
	{
		return;
	}
	// 같은 보스 처치가 두 번 들어와도 단계가 두 칸 넘어가지 않게 한다.
	if (HBGameState->GetRushPhase() != EHBRushPhase::Boss)
	{
		UE_LOG(LogHBRush, Warning, TEXT("NotifyBossDefeated 무시: 현재 단계가 Boss가 아님 (%s)"), *UEnum::GetValueAsString(HBGameState->GetRushPhase()));
		return;
	}
	if (!RushData)
	{
		UE_LOG(LogHBRush, Warning, TEXT("NotifyBossDefeated 무시: RushData가 비어 있음"));
		return;
	}

	const int32 BossIndex = HBGameState->GetCurrentBossIndex();
	const bool bLastBoss = BossIndex + 1 >= RushData->Bosses.Num();
	UE_LOG(LogHBRush, Log, TEXT("보스 처치: Index %d / 보스 수 %d (%s)"), BossIndex, RushData->Bosses.Num(), *GetNameSafe(Boss));

	// 정비 내용(부활, 보급, 제한 시간)은 6주차. 지금은 단계만 넘긴다.
	HBGameState->SetRushPhase(bLastBoss ? EHBRushPhase::Result : EHBRushPhase::Maintenance);
}

void AHBGameMode::NotifyReadyStateChanged(AController* Player)
{
	const AHBPlayerState* PlayerState = Player ? Player->GetPlayerState<AHBPlayerState>() : nullptr;
	UE_LOG(LogHBRush, Log, TEXT("준비 변경: %s → %s"),
		PlayerState ? *PlayerState->GetPlayerName() : TEXT("?"),
		PlayerState && PlayerState->IsReady() ? TEXT("준비") : TEXT("해제"));

	EvaluateReadyState();
}

void AHBGameMode::EvaluateReadyState(const AController* Leaving)
{
	AHBGameState* HBGameState = GetGameState<AHBGameState>();
	if (!HBGameState || HBGameState->GetRushPhase() != EHBRushPhase::Ready)
	{
		return;
	}

	FString Reason;
	const bool bCanStart = CanStartRush(Leaving, Reason);
	const bool bCounting = GetWorldTimerManager().IsTimerActive(ReadyCountdownTimer);

	if (bCanStart && !bCounting)
	{
		const float Countdown = GameRules->ReadyCountdown;
		UE_LOG(LogHBRush, Log, TEXT("전원 준비: %.1f초 뒤 출격"), Countdown);

		if (Countdown <= 0.0f)
		{
			OnReadyCountdownFinished();
			return;
		}

		HBGameState->SetRushPhase(EHBRushPhase::Ready, HBGameState->GetServerWorldTimeSeconds() + Countdown);
		GetWorldTimerManager().SetTimer(ReadyCountdownTimer, this, &AHBGameMode::OnReadyCountdownFinished, Countdown, false);
	}
	else if (!bCanStart && bCounting)
	{
		CancelReadyCountdown(Reason);
	}
}

bool AHBGameMode::CanStartRush(const AController* Leaving, FString& OutReason) const
{
	if (!GameRules)
	{
		OutReason = TEXT("GameRules가 비어 있음");
		UE_LOG(LogHBRush, Warning, TEXT("출격 불가: %s"), *OutReason);
		return false;
	}
	if (!RushData || RushData->Bosses.IsEmpty())
	{
		OutReason = TEXT("RushData가 비어 있거나 보스가 없음");
		UE_LOG(LogHBRush, Warning, TEXT("출격 불가: %s"), *OutReason);
		return false;
	}

	int32 NumPlayers = 0;
	for (const APlayerState* PlayerState : GameState->PlayerArray)
	{
		const AHBPlayerState* HBPlayerState = Cast<AHBPlayerState>(PlayerState);
		if (!HBPlayerState || HBPlayerState->IsInactive() || HBPlayerState->IsOnlyASpectator())
		{
			continue;
		}
		if (Leaving && HBPlayerState->GetOwner() == Leaving)
		{
			continue;
		}

		++NumPlayers;
		if (!HBPlayerState->IsReady())
		{
			OutReason = FString::Printf(TEXT("%s 준비 안 함"), *HBPlayerState->GetPlayerName());
			return false;
		}
	}

	if (NumPlayers < GameRules->MinPlayersToStart)
	{
		OutReason = FString::Printf(TEXT("인원 부족 (%d / 최소 %d)"), NumPlayers, GameRules->MinPlayersToStart);
		return false;
	}

	return true;
}

void AHBGameMode::CancelReadyCountdown(const FString& Reason)
{
	GetWorldTimerManager().ClearTimer(ReadyCountdownTimer);

	if (AHBGameState* HBGameState = GetGameState<AHBGameState>())
	{
		// 단계는 Ready 그대로, 끝 시간만 0으로 돌린다 (UI는 0이면 카운트다운 없음).
		HBGameState->SetRushPhase(EHBRushPhase::Ready, 0.0f);
	}
	UE_LOG(LogHBRush, Log, TEXT("출격 카운트다운 취소: %s"), *Reason);
}

void AHBGameMode::OnReadyCountdownFinished()
{
	AHBGameState* HBGameState = GetGameState<AHBGameState>();
	if (!HBGameState || HBGameState->GetRushPhase() != EHBRushPhase::Ready)
	{
		return;
	}

	// 카운트다운 중 조건이 깨지면 이미 취소됐어야 하지만, 끝나는 순간에 한 번 더 확인한다.
	FString Reason;
	if (!CanStartRush(nullptr, Reason))
	{
		CancelReadyCountdown(Reason);
		return;
	}

	const FGuid NewRushId = FGuid::NewGuid();
	HBGameState->SetRushId(NewRushId);
	HBGameState->SetCurrentBossIndex(0);
	ResetAllReady();
	// TODO(Core 2주차): 보스전마다 DownCount 0으로 초기화

	UE_LOG(LogHBRush, Log, TEXT("출격: RushId %s"), *NewRushId.ToString());
	HBGameState->SetRushPhase(EHBRushPhase::Boss);
}

void AHBGameMode::ResetAllReady()
{
	for (APlayerState* PlayerState : GameState->PlayerArray)
	{
		if (AHBPlayerState* HBPlayerState = Cast<AHBPlayerState>(PlayerState))
		{
			HBPlayerState->SetIsReady(false);
		}
	}
}
