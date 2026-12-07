#include "Core/HBPlayerController.h"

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
	// TODO(Core): 단계(Ready)·생존 상태 확인 후 AHBPlayerState::SetIsReady, GameMode에 준비 변경 알림
}

void AHBPlayerController::Server_Interact_Implementation(AActor* Target)
{
	// TODO(Core): IHBInteractable 구현 여부, 거리(MaxInteractDistance × 1.2), CanInteract 재확인 후 Interact
}
