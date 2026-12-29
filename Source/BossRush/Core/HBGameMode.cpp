#include "Core/HBGameMode.h"
#include "BossRush.h"
#include "Boss/HBBossCharacter.h"
#include "Boss/HBBossDataAsset.h"
#include "Components/CapsuleComponent.h"
#include "Core/HBCharacterBase.h"
#include "EngineUtils.h"
#include "Core/HBGameRulesDataAsset.h"
#include "Core/HBGameState.h"
#include "Core/HBHealthComponent.h"
#include "Core/HBPlayerController.h"
#include "Core/HBPlayerState.h"
#include "Rush/HBRushDataAsset.h"
#include "TimerManager.h"
#include "Types/HBGameplayTags.h"

namespace
{
	/** 컨트롤러가 조종 중인 캐릭터의 상태 태그를 켜고 끈다 (서버에서 부르면 복제됨) */
	void SetPawnStateTag(const AController* Controller, const FGameplayTag& Tag, bool bEnabled)
	{
		if (AHBCharacterBase* Character = Controller ? Cast<AHBCharacterBase>(Controller->GetPawn()) : nullptr)
		{
			Character->SetStateTag(Tag, bEnabled);
		}
	}

	FString GetPlayerNameSafe(const APlayerState* PlayerState)
	{
		return PlayerState ? PlayerState->GetPlayerName() : TEXT("?");
	}
}

AHBGameMode::AHBGameMode()
{
	GameStateClass = AHBGameState::StaticClass();
	PlayerStateClass = AHBPlayerState::StaticClass();
	PlayerControllerClass = AHBPlayerController::StaticClass();
	// DefaultPawnClass는 Player 파트의 캐릭터 블루프린트를 BP_HBGameMode에서 지정한다.
}

void AHBGameMode::StartPlay()
{
	// 액터들의 BeginPlay에서도 읽을 수 있게 Super보다 먼저 넣는다.
	if (AHBGameState* HBGameState = GetGameState<AHBGameState>())
	{
		HBGameState->SetGameRules(GameRules);
	}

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
	// 나가는 사람의 출혈 타이머와, 그 사람이 낀 소생을 먼저 정리한다.
	if (Exiting)
	{
		ClearBleedOutTimer(Exiting->GetPlayerState<AHBPlayerState>());
		CancelRevivesInvolving(Exiting, TEXT("접속 종료"));
	}

	Super::Logout(Exiting);

	// 이 시점에는 나가는 사람의 PlayerState가 아직 PlayerArray에 있으므로 빼고 센다.
	EvaluateReadyState(Exiting);
	// 남은 사람이 모두 다운이면 실패
	CheckRushWipe(Exiting);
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

	ResetAllDownCounts();
	HBGameState->SetCurrentBossIndex(NextIndex);
	HBGameState->SetRushPhase(EHBRushPhase::Boss);
	SpawnCurrentBoss();
}

void AHBGameMode::HandlePlayerHealthDepleted(AController* Victim)
{
	AHBGameState* HBGameState = GetGameState<AHBGameState>();
	AHBPlayerState* HBPlayerState = Victim ? Victim->GetPlayerState<AHBPlayerState>() : nullptr;
	if (!HBGameState || !HBPlayerState || !GameRules)
	{
		UE_LOG(LogHBRush, Warning, TEXT("HandlePlayerHealthDepleted 무시: GameState, PlayerState 또는 GameRules 없음 (%s)"), *GetNameSafe(Victim));
		return;
	}
	// 다운·사망은 보스전에서만. 다른 단계에서는 피해가 없어야 하므로 경고만 남긴다.
	if (HBGameState->GetRushPhase() != EHBRushPhase::Boss)
	{
		UE_LOG(LogHBRush, Warning, TEXT("체력 0이지만 다운 처리 안 함: 현재 단계 %s (%s)"),
			*UEnum::GetValueAsString(HBGameState->GetRushPhase()), *GetPlayerNameSafe(HBPlayerState));
		return;
	}
	if (HBPlayerState->GetLifeState() != EHBPlayerLifeState::Alive)
	{
		return;
	}

	// 다운된 사람이 누군가를 소생하던 중이었으면 취소
	CancelRevivesInvolving(Victim, TEXT("소생자 다운"));

	const int32 NewDownCount = HBPlayerState->GetDownCount() + 1;
	HBPlayerState->SetDownCount(NewDownCount);

	if (NewDownCount > GameRules->MaxDownsPerBoss || GameRules->BleedOutDuration <= 0.0f)
	{
		KillPlayer(HBPlayerState, FString::Printf(TEXT("다운 횟수 초과 (%d / 최대 %d)"), NewDownCount, GameRules->MaxDownsPerBoss));
		return;
	}

	const float BleedOutDuration = GameRules->BleedOutDuration;
	HBPlayerState->SetLifeState(EHBPlayerLifeState::Downed, HBGameState->GetServerWorldTimeSeconds() + BleedOutDuration);
	SetPawnStateTag(Victim, HBGameplayTags::State_Player_Downed, true);

	FTimerHandle& BleedOutTimer = BleedOutTimers.FindOrAdd(HBPlayerState);
	GetWorldTimerManager().SetTimer(BleedOutTimer,
		FTimerDelegate::CreateUObject(this, &AHBGameMode::OnBleedOut, TWeakObjectPtr<AHBPlayerState>(HBPlayerState)),
		BleedOutDuration, false);

	UE_LOG(LogHBRush, Log, TEXT("다운: %s (%d / 최대 %d), 출혈 %.1f초"),
		*GetPlayerNameSafe(HBPlayerState), NewDownCount, GameRules->MaxDownsPerBoss, BleedOutDuration);

	CheckRushWipe();
}

void AHBGameMode::RevivePlayer(AController* Target)
{
	AHBPlayerState* HBPlayerState = Target ? Target->GetPlayerState<AHBPlayerState>() : nullptr;
	if (!HBPlayerState || HBPlayerState->GetLifeState() != EHBPlayerLifeState::Downed || !GameRules)
	{
		return;
	}

	ClearBleedOutTimer(HBPlayerState);
	HBPlayerState->SetLifeState(EHBPlayerLifeState::Alive);
	SetPawnStateTag(Target, HBGameplayTags::State_Player_Downed, false);

	const AHBCharacterBase* Character = Cast<AHBCharacterBase>(Target->GetPawn());
	if (UHBHealthComponent* HealthComponent = Character ? Character->GetHealthComponent() : nullptr)
	{
		const float MaxHP = HealthComponent->GetMaxHP();
		HealthComponent->SetHealth(MaxHP * GameRules->ReviveHealthRatio, MaxHP);
	}

	UE_LOG(LogHBRush, Log, TEXT("소생 완료: %s, 체력 %.0f%%"), *GetPlayerNameSafe(HBPlayerState), GameRules->ReviveHealthRatio * 100.0f);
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

	// 보스가 직접 알렸으면 보스가 시체 시간 뒤 스스로 사라진다. 테스트 명령(Boss 없음)이면 여기서 치운다.
	if (Boss)
	{
		HBGameState->SetCurrentBoss(nullptr);
	}
	else
	{
		DespawnCurrentBoss();
	}

	// 정비 내용(부활, 보급, 제한 시간)은 6주차. 지금은 단계만 넘긴다. 다운된 사람의 출혈은 정비 중에도 계속 흐른다.
	if (bLastBoss)
	{
		ClearAllDownTimers();
		// Result로 바꾸기 전에 넣어야 OnRushPhaseChanged 시점에 맞는 값이 보인다.
		HBGameState->SetRushCleared(true);
		HBGameState->SetRushPhase(EHBRushPhase::Result);
	}
	else
	{
		HBGameState->SetRushPhase(EHBRushPhase::Maintenance);
	}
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
	ResetAllDownCounts();
	HBGameState->SetRushCleared(false);

	UE_LOG(LogHBRush, Log, TEXT("출격: RushId %s"), *NewRushId.ToString());
	HBGameState->SetRushPhase(EHBRushPhase::Boss);
	SpawnCurrentBoss();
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

void AHBGameMode::ResetAllDownCounts()
{
	for (APlayerState* PlayerState : GameState->PlayerArray)
	{
		if (AHBPlayerState* HBPlayerState = Cast<AHBPlayerState>(PlayerState))
		{
			HBPlayerState->SetDownCount(0);
		}
	}
}

// ---- 보스 스폰 ----

void AHBGameMode::SpawnCurrentBoss()
{
	AHBGameState* HBGameState = GetGameState<AHBGameState>();
	if (!HBGameState || !RushData)
	{
		return;
	}

	const int32 BossIndex = HBGameState->GetCurrentBossIndex();
	UHBBossDataAsset* BossData = RushData->Bosses.IsValidIndex(BossIndex) ? RushData->Bosses[BossIndex].Get() : nullptr;
	if (!BossData || !BossData->BossClass || !BossData->BossClass->IsChildOf(AHBBossCharacter::StaticClass()))
	{
		UE_LOG(LogHBRush, Warning, TEXT("보스 스폰 안 함: Index %d의 보스 에셋이 없거나 BossClass가 AHBBossCharacter 하위가 아님 (%s)"),
			BossIndex, *GetNameSafe(BossData));
		return;
	}

	AActor* SpawnPoint = nullptr;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(BossSpawnTag))
		{
			SpawnPoint = *It;
			break;
		}
	}
	if (!SpawnPoint)
	{
		UE_LOG(LogHBRush, Warning, TEXT("보스 스폰 안 함: 태그 %s를 가진 액터가 레벨에 없음 (Target Point를 놓고 Actor Tags에 추가)"),
			*BossSpawnTag.ToString());
		return;
	}

	DespawnCurrentBoss();

	// Target Point는 바닥에 놓이므로 캡슐 반 높이만큼 올려서 스폰한다.
	FTransform SpawnTransform(SpawnPoint->GetActorRotation(), SpawnPoint->GetActorLocation());
	if (const ACharacter* DefaultBoss = BossData->BossClass->GetDefaultObject<ACharacter>())
	{
		if (const UCapsuleComponent* Capsule = DefaultBoss->GetCapsuleComponent())
		{
			SpawnTransform.AddToTranslation(FVector(0.0, 0.0, Capsule->GetScaledCapsuleHalfHeight()));
		}
	}

	// BeginPlay 전에 BossData를 넣어야 하므로 지연 스폰한다.
	AHBBossCharacter* Boss = GetWorld()->SpawnActorDeferred<AHBBossCharacter>(BossData->BossClass, SpawnTransform, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!Boss)
	{
		UE_LOG(LogHBRush, Warning, TEXT("보스 스폰 실패: %s"), *GetNameSafe(BossData->BossClass));
		return;
	}
	Boss->InitializeFromData(BossData);
	Boss->FinishSpawning(SpawnTransform);

	HBGameState->SetCurrentBoss(Boss);
	UE_LOG(LogHBRush, Log, TEXT("보스 스폰: Index %d, %s at %s"), BossIndex, *Boss->GetName(), *SpawnTransform.GetLocation().ToCompactString());
}

void AHBGameMode::DespawnCurrentBoss()
{
	AHBGameState* HBGameState = GetGameState<AHBGameState>();
	AHBBossCharacter* Boss = HBGameState ? HBGameState->GetCurrentBoss() : nullptr;
	if (!Boss)
	{
		return;
	}

	HBGameState->SetCurrentBoss(nullptr);
	// 보스 공격 판정 도중(피해 → 전멸 → 여기)에 불릴 수 있으므로 바로 Destroy하지 않고 다음 틱 이후로 미룬다.
	Boss->SetLifeSpan(0.1f);
	UE_LOG(LogHBRush, Log, TEXT("보스 제거: %s"), *Boss->GetName());
}

// ---- 다운 · 사망 · 전멸 ----

void AHBGameMode::KillPlayer(AHBPlayerState* Victim, const FString& Reason)
{
	if (!Victim || Victim->GetLifeState() == EHBPlayerLifeState::Dead)
	{
		return;
	}

	AController* Controller = Cast<AController>(Victim->GetOwner());
	ClearBleedOutTimer(Victim);
	CancelRevivesInvolving(Controller, TEXT("소생자 또는 대상 사망"));

	Victim->SetLifeState(EHBPlayerLifeState::Dead);
	UE_LOG(LogHBRush, Log, TEXT("사망: %s (%s)"), *GetPlayerNameSafe(Victim), *Reason);

	// 폰을 정리하고 관전으로 바꾼다. 정비 단계(6주차)에서 RestartPlayer로 다시 스폰한다.
	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		APawn* Pawn = PlayerController->GetPawn();
		PlayerController->UnPossess();
		if (Pawn)
		{
			Pawn->Destroy();
		}
		// 서버 쪽 컨트롤러 상태와 클라이언트 쪽 상태를 둘 다 바꾼다. 관전 폰은 각자 로컬에서 스폰된다.
		PlayerController->ChangeState(NAME_Spectating);
		PlayerController->ClientGotoState(NAME_Spectating);
	}

	CheckRushWipe();
}

void AHBGameMode::OnBleedOut(TWeakObjectPtr<AHBPlayerState> Victim)
{
	BleedOutTimers.Remove(Victim);

	// 그 사이 소생됐거나 이미 사망 처리됐으면 아무 일도 안 한다.
	if (Victim.IsValid() && Victim->GetLifeState() == EHBPlayerLifeState::Downed)
	{
		KillPlayer(Victim.Get(), TEXT("출혈"));
	}
}

void AHBGameMode::ClearBleedOutTimer(AHBPlayerState* Player)
{
	if (!Player)
	{
		return;
	}
	if (FTimerHandle* BleedOutTimer = BleedOutTimers.Find(Player))
	{
		GetWorldTimerManager().ClearTimer(*BleedOutTimer);
		BleedOutTimers.Remove(Player);
	}
}

void AHBGameMode::CheckRushWipe(const AController* Leaving)
{
	AHBGameState* HBGameState = GetGameState<AHBGameState>();
	if (!HBGameState || HBGameState->GetRushPhase() != EHBRushPhase::Boss)
	{
		return;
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
		if (HBPlayerState->GetLifeState() == EHBPlayerLifeState::Alive)
		{
			return;
		}
	}

	if (NumPlayers == 0)
	{
		return;
	}

	UE_LOG(LogHBRush, Log, TEXT("러시 실패: 전멸 (%d명 모두 다운 또는 사망)"), NumPlayers);
	ClearAllDownTimers();
	DespawnCurrentBoss();
	// Result로 바꾸기 전에 넣어야 OnRushPhaseChanged 시점에 맞는 값이 보인다.
	HBGameState->SetRushCleared(false);
	HBGameState->SetRushPhase(EHBRushPhase::Result);
}

void AHBGameMode::ClearAllDownTimers()
{
	for (TPair<TWeakObjectPtr<AHBPlayerState>, FTimerHandle>& Pair : BleedOutTimers)
	{
		GetWorldTimerManager().ClearTimer(Pair.Value);
	}
	BleedOutTimers.Empty();

	for (int32 Index = ActiveRevives.Num() - 1; Index >= 0; --Index)
	{
		EndReviveAt(Index, TEXT("러시 종료"));
	}
}

// ---- 소생 ----

void AHBGameMode::NotifyPlayerDamaged(AController* Player)
{
	StopRevive(Player, TEXT("소생자 피격"));
}

bool AHBGameMode::StartRevive(AController* Reviver, AController* Target)
{
	const AHBPlayerState* ReviverState = Reviver ? Reviver->GetPlayerState<AHBPlayerState>() : nullptr;
	const AHBPlayerState* TargetState = Target ? Target->GetPlayerState<AHBPlayerState>() : nullptr;

	FString Reason;
	if (!GameRules)
	{
		Reason = TEXT("GameRules가 비어 있음");
	}
	else if (!ReviverState || !TargetState || Reviver == Target)
	{
		Reason = TEXT("소생자 또는 대상이 잘못됨");
	}
	else if (ReviverState->GetLifeState() != EHBPlayerLifeState::Alive)
	{
		Reason = TEXT("소생자가 살아 있지 않음");
	}
	else if (TargetState->GetLifeState() != EHBPlayerLifeState::Downed)
	{
		Reason = TEXT("대상이 다운 상태가 아님");
	}
	else if (!IsWithinInteractDistance(Reviver->GetPawn(), Target->GetPawn()))
	{
		Reason = TEXT("거리 초과");
	}
	else if (FindReviveIndexByReviver(Reviver) != INDEX_NONE)
	{
		Reason = TEXT("소생자가 이미 소생 중");
	}
	else if (ActiveRevives.ContainsByPredicate([Target](const FHBActiveRevive& Revive) { return Revive.Target.Get() == Target; }))
	{
		Reason = TEXT("대상이 이미 다른 사람에게 소생받는 중");
	}

	if (!Reason.IsEmpty())
	{
		UE_LOG(LogHBRush, Log, TEXT("소생 거부: %s → %s (%s)"), *GetPlayerNameSafe(ReviverState), *GetPlayerNameSafe(TargetState), *Reason);
		return false;
	}

	const float ReviveDuration = GameRules->ReviveDuration;
	if (ReviveDuration <= 0.0f)
	{
		RevivePlayer(Target);
		return true;
	}

	FHBActiveRevive& Revive = ActiveRevives.AddDefaulted_GetRef();
	Revive.Reviver = Reviver;
	Revive.Target = Target;
	GetWorldTimerManager().SetTimer(Revive.FinishTimer,
		FTimerDelegate::CreateUObject(this, &AHBGameMode::OnReviveFinished, TWeakObjectPtr<AController>(Reviver)),
		ReviveDuration, false);

	if (!GetWorldTimerManager().IsTimerActive(ReviveCheckTimer))
	{
		GetWorldTimerManager().SetTimer(ReviveCheckTimer, this, &AHBGameMode::CheckActiveRevives, ReviveCheckInterval, true);
	}

	SetPawnStateTag(Reviver, HBGameplayTags::State_Player_Reviving, true);
	UE_LOG(LogHBRush, Log, TEXT("소생 시작: %s → %s (%.1f초)"), *GetPlayerNameSafe(ReviverState), *GetPlayerNameSafe(TargetState), ReviveDuration);
	return true;
}

void AHBGameMode::StopRevive(AController* Reviver, const FString& Reason)
{
	const int32 Index = FindReviveIndexByReviver(Reviver);
	if (Index != INDEX_NONE)
	{
		EndReviveAt(Index, Reason);
	}
}

bool AHBGameMode::IsWithinInteractDistance(const AActor* A, const AActor* B) const
{
	if (!GameRules || !A || !B)
	{
		return false;
	}
	const float MaxDistance = GameRules->MaxInteractDistance * InteractDistanceTolerance;
	return FVector::DistSquared(A->GetActorLocation(), B->GetActorLocation()) <= FMath::Square(MaxDistance);
}

void AHBGameMode::EndReviveAt(int32 Index, const FString& Reason)
{
	if (!ActiveRevives.IsValidIndex(Index))
	{
		return;
	}

	FHBActiveRevive& Revive = ActiveRevives[Index];
	GetWorldTimerManager().ClearTimer(Revive.FinishTimer);
	SetPawnStateTag(Revive.Reviver.Get(), HBGameplayTags::State_Player_Reviving, false);

	if (!Reason.IsEmpty())
	{
		const APlayerState* ReviverState = Revive.Reviver.IsValid() ? Revive.Reviver->PlayerState.Get() : nullptr;
		const APlayerState* TargetState = Revive.Target.IsValid() ? Revive.Target->PlayerState.Get() : nullptr;
		UE_LOG(LogHBRush, Log, TEXT("소생 취소: %s → %s (%s)"), *GetPlayerNameSafe(ReviverState), *GetPlayerNameSafe(TargetState), *Reason);
	}

	ActiveRevives.RemoveAt(Index);
	if (ActiveRevives.IsEmpty())
	{
		GetWorldTimerManager().ClearTimer(ReviveCheckTimer);
	}
}

void AHBGameMode::CancelRevivesInvolving(const AController* Player, const FString& Reason)
{
	if (!Player)
	{
		return;
	}
	for (int32 Index = ActiveRevives.Num() - 1; Index >= 0; --Index)
	{
		if (ActiveRevives[Index].Reviver.Get() == Player || ActiveRevives[Index].Target.Get() == Player)
		{
			EndReviveAt(Index, Reason);
		}
	}
}

bool AHBGameMode::IsReviveStillValid(const FHBActiveRevive& Revive, FString& OutReason) const
{
	const AController* Reviver = Revive.Reviver.Get();
	const AController* Target = Revive.Target.Get();
	const AHBPlayerState* ReviverState = Reviver ? Reviver->GetPlayerState<AHBPlayerState>() : nullptr;
	const AHBPlayerState* TargetState = Target ? Target->GetPlayerState<AHBPlayerState>() : nullptr;

	if (!ReviverState || !TargetState)
	{
		OutReason = TEXT("소생자 또는 대상 없음");
		return false;
	}
	if (ReviverState->GetLifeState() != EHBPlayerLifeState::Alive)
	{
		OutReason = TEXT("소생자가 살아 있지 않음");
		return false;
	}
	if (TargetState->GetLifeState() != EHBPlayerLifeState::Downed)
	{
		OutReason = TEXT("대상이 다운 상태가 아님");
		return false;
	}
	if (!IsWithinInteractDistance(Reviver->GetPawn(), Target->GetPawn()))
	{
		OutReason = TEXT("거리 초과");
		return false;
	}
	return true;
}

void AHBGameMode::CheckActiveRevives()
{
	for (int32 Index = ActiveRevives.Num() - 1; Index >= 0; --Index)
	{
		FString Reason;
		if (!IsReviveStillValid(ActiveRevives[Index], Reason))
		{
			EndReviveAt(Index, Reason);
		}
	}
}

void AHBGameMode::OnReviveFinished(TWeakObjectPtr<AController> Reviver)
{
	const int32 Index = FindReviveIndexByReviver(Reviver.Get());
	if (Index == INDEX_NONE)
	{
		return;
	}

	// 마지막 확인 주기와 끝나는 순간 사이에 조건이 깨졌을 수 있으므로 한 번 더 확인한다.
	FString Reason;
	if (!IsReviveStillValid(ActiveRevives[Index], Reason))
	{
		EndReviveAt(Index, Reason);
		return;
	}

	AController* Target = ActiveRevives[Index].Target.Get();
	EndReviveAt(Index, FString());
	RevivePlayer(Target);
}

int32 AHBGameMode::FindReviveIndexByReviver(const AController* Reviver) const
{
	if (!Reviver)
	{
		return INDEX_NONE;
	}
	return ActiveRevives.IndexOfByPredicate([Reviver](const FHBActiveRevive& Revive) { return Revive.Reviver.Get() == Reviver; });
}
