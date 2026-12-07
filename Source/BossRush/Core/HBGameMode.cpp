#include "Core/HBGameMode.h"
#include "Core/HBGameState.h"
#include "Core/HBPlayerController.h"
#include "Core/HBPlayerState.h"

AHBGameMode::AHBGameMode()
{
	GameStateClass = AHBGameState::StaticClass();
	PlayerStateClass = AHBPlayerState::StaticClass();
	PlayerControllerClass = AHBPlayerController::StaticClass();
	// DefaultPawnClass는 Player 파트의 캐릭터 블루프린트를 BP_HBGameMode에서 지정한다.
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
	// TODO(Core): 다음 단계 전환 (Boss → Maintenance 또는 Result)
}

void AHBGameMode::NotifyReadyStateChanged(AController* Player)
{
	// TODO(Core): 전원 준비면 ReadyCountdown 후 출격, 카운트다운 중 준비 해제면 취소
}
