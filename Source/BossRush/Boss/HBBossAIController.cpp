#include "Boss/HBBossAIController.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BossRush.h"
#include "Boss/HBBossCharacter.h"
#include "Core/HBPlayerState.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"

const FName AHBBossAIController::TargetActorKeyName(TEXT("TargetActor"));

AHBBossAIController::AHBBossAIController()
{
	// 보스 AI는 서버에만 있으면 된다. 결과(위치, 대상, 태그)는 보스 액터가 복제한다.
	bWantsPlayerState = false;
}

AHBBossCharacter* AHBBossAIController::GetBoss() const
{
	return Cast<AHBBossCharacter>(GetPawn());
}

void AHBBossAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	const AHBBossCharacter* Boss = Cast<AHBBossCharacter>(InPawn);
	UBehaviorTree* Tree = Boss ? Boss->GetBehaviorTree() : nullptr;
	if (!Tree)
	{
		UE_LOG(LogHBBoss, Warning, TEXT("%s: BehaviorTree가 비어 있음. AI가 움직이지 않음 (BP_Boss에서 BT 지정)"), *GetNameSafe(InPawn));
		return;
	}

	// BT에 지정된 블랙보드(BB_Boss)도 같이 준비된다.
	RunBehaviorTree(Tree);
	UE_LOG(LogHBBoss, Log, TEXT("보스 AI 시작: %s, BT %s"), *GetNameSafe(InPawn), *Tree->GetName());
}

void AHBBossAIController::GetAlivePlayers(TArray<APawn*>& OutPlayers) const
{
	OutPlayers.Reset();
	const AGameStateBase* GameState = GetWorld()->GetGameState();
	if (!GameState)
	{
		return;
	}
	for (const APlayerState* EachPlayerState : GameState->PlayerArray)
	{
		const AHBPlayerState* HBPlayerState = Cast<AHBPlayerState>(EachPlayerState);
		if (!HBPlayerState || HBPlayerState->IsOnlyASpectator() || HBPlayerState->GetLifeState() != EHBPlayerLifeState::Alive)
		{
			continue;
		}
		if (APawn* PlayerPawn = HBPlayerState->GetPawn())
		{
			OutPlayers.Add(PlayerPawn);
		}
	}
}

APawn* AHBBossAIController::FindNearestAlivePlayer() const
{
	const APawn* MyPawn = GetPawn();
	if (!MyPawn)
	{
		return nullptr;
	}

	TArray<APawn*> Players;
	GetAlivePlayers(Players);
	APawn* Nearest = nullptr;
	double NearestDistSq = TNumericLimits<double>::Max();
	for (APawn* PlayerPawn : Players)
	{
		const double DistSq = FVector::DistSquared(MyPawn->GetActorLocation(), PlayerPawn->GetActorLocation());
		if (DistSq < NearestDistSq)
		{
			NearestDistSq = DistSq;
			Nearest = PlayerPawn;
		}
	}
	return Nearest;
}

APawn* AHBBossAIController::FindRandomAlivePlayer(float MaxDistance) const
{
	const APawn* MyPawn = GetPawn();
	if (!MyPawn)
	{
		return nullptr;
	}

	TArray<APawn*> Players;
	GetAlivePlayers(Players);
	Players.RemoveAll([MyPawn, MaxDistance](const APawn* PlayerPawn)
	{
		return FVector::Dist2D(MyPawn->GetActorLocation(), PlayerPawn->GetActorLocation()) > MaxDistance;
	});
	return Players.IsEmpty() ? nullptr : Players[FMath::RandHelper(Players.Num())];
}

AActor* AHBBossAIController::UpdateTarget()
{
	AHBBossCharacter* Boss = GetBoss();
	if (!Boss || Boss->IsDefeated())
	{
		return nullptr;
	}

	APawn* NewTarget = FindNearestAlivePlayer();
	Boss->SetCurrentTarget(NewTarget);

	if (UBlackboardComponent* BlackboardComp = GetBlackboardComponent())
	{
		BlackboardComp->SetValueAsObject(TargetActorKeyName, NewTarget);
	}
	return NewTarget;
}
