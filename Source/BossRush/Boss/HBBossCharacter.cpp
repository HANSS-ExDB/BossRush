#include "Boss/HBBossCharacter.h"
#include "AIController.h"
#include "Animation/AnimMontage.h"
#include "BossRush.h"
#include "BrainComponent.h"
#include "Boss/HBBossAIController.h"
#include "Boss/HBBossDataAsset.h"
#include "Boss/HBBossPart.h"
#include "Boss/HBBossPatternComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Core/HBGameMode.h"
#include "Core/HBHealthComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "Types/HBGameplayTags.h"
#include "UnrealEngine.h"

/** TEMP(Test): 보스 체력·상태 글자. 기본은 꺼짐. 콘솔에서 hb.Boss.Debug 1 */
static TAutoConsoleVariable<bool> CVarBossDebug(
	TEXT("hb.Boss.Debug"),
	false,
	TEXT("보스 머리 위에 체력, 상태, 약점 부위 체력을 표시한다 (0: 끄기, 1: 켜기)"));

AHBBossCharacter::AHBBossCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PatternComponent = CreateDefaultSubobject<UHBBossPatternComponent>(TEXT("PatternComponent"));

	// 체력바 UI가 거리와 상관없이 값을 읽어야 한다.
	bAlwaysRelevant = true;

	// 레벨에 놓아도, GameMode가 스폰해도 보스 AI가 빙의한다.
	AIControllerClass = AHBBossAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	// 총알은 캡슐을 지나 메시(본)에 맞는다.
	GetCapsuleComponent()->SetCollisionProfileName(TEXT("EnemyCapsule"));
	GetMesh()->SetCollisionProfileName(TEXT("EnemyMesh"));
	// 서버 화면에 보스가 안 보여도 본과 약점 부위가 움직여야 판정이 맞는다.
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;

	// 이동 방향으로 몸을 돌린다. 공격 때는 패턴 컴포넌트가 대상 쪽으로 직접 돌린다.
	bUseControllerRotationYaw = false;
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->bOrientRotationToMovement = true;
		Movement->RotationRate = FRotator(0.0, 360.0, 0.0);
		// 템플릿 ABP는 가속도가 있어야 걷는 애니메이션을 켠다. AI 이동도 가속도로 움직이게 한다.
		Movement->GetNavMovementProperties()->bUseAccelerationForPaths = true;
	}
}

void AHBBossCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AHBBossCharacter, BossData);
	DOREPLIFETIME(AHBBossCharacter, CurrentTarget);
	DOREPLIFETIME(AHBBossCharacter, Parts);
	DOREPLIFETIME(AHBBossCharacter, bDefeated);
}

void AHBBossCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		// 레벨에 직접 놓은 보스(테스트용)는 GameMode를 거치지 않으므로 블루프린트 기본 BossData로 맞춘다.
		if (!bInitialized && BossData)
		{
			InitializeFromData(BossData);
		}
		if (!bInitialized)
		{
			UE_LOG(LogHBBoss, Warning, TEXT("%s: BossData가 비어 있음. 체력·이동 속도·패턴이 기본값 (BP 기본값이나 RushData에서 지정)"), *GetName());
		}
		SpawnParts();
	}

#if ENABLE_DRAW_DEBUG
	if (bDrawDebugInfo && GetNetMode() != NM_DedicatedServer)
	{
		GetWorldTimerManager().SetTimer(DebugInfoTimer, this, &AHBBossCharacter::DrawDebugInfo, 0.1f, true);
	}
#endif
}

void AHBBossCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (HasAuthority())
	{
		for (AHBBossPart* Part : Parts)
		{
			if (IsValid(Part))
			{
				Part->Destroy();
			}
		}
	}
	Super::EndPlay(EndPlayReason);
}

void AHBBossCharacter::InitializeFromData(UHBBossDataAsset* InBossData)
{
	if (!HasAuthority() || !InBossData)
	{
		return;
	}

	BossData = InBossData;
	bInitialized = true;

	HealthComponent->SetHealth(BossData->MaxHP, BossData->MaxHP);
	GetCharacterMovement()->MaxWalkSpeed = BossData->MoveSpeed;

	UE_LOG(LogHBBoss, Log, TEXT("보스 초기화: %s (%s) HP %.0f, 속도 %.0f, 패턴 표 %s, 부위 %d개"),
		*GetName(), *BossData->BossId.ToString(), BossData->MaxHP, BossData->MoveSpeed, *GetNameSafe(BossData->PatternTable), BossData->Parts.Num());
}

// ---- 약점 부위 ----

void AHBBossCharacter::SpawnParts()
{
	if (!BossData)
	{
		return;
	}

	for (const FHBBossPartConfig& Config : BossData->Parts)
	{
		if (!Config.PartClass || !GetMesh()->DoesSocketExist(Config.SocketName))
		{
			UE_LOG(LogHBBoss, Warning, TEXT("약점 부위 건너뜀: %s (PartClass %s, 소켓 %s)"),
				*Config.PartId.ToString(), *GetNameSafe(Config.PartClass), *Config.SocketName.ToString());
			continue;
		}

		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = this;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AHBBossPart* Part = GetWorld()->SpawnActor<AHBBossPart>(Config.PartClass, GetActorTransform(), SpawnParams);
		if (!Part)
		{
			continue;
		}
		Part->InitializePart(Config);
		// 붙인 위치와 크기는 엔진의 부착 복제로 클라이언트에 전달된다.
		Part->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetIncludingScale, Config.SocketName);
		Part->SetActorRelativeTransform(Config.RelativeTransform);
		Parts.Add(Part);
	}
}

bool AHBBossCharacter::HasUnbrokenPart() const
{
	return Parts.ContainsByPredicate([](const AHBBossPart* Part) { return IsValid(Part) && !Part->IsBroken(); });
}

void AHBBossCharacter::ExposeWeakPoints(float Duration)
{
	if (!HasAuthority() || bDefeated || Duration <= 0.0f || !HasUnbrokenPart())
	{
		return;
	}

	for (AHBBossPart* Part : Parts)
	{
		if (IsValid(Part))
		{
			Part->SetExposed(true);
		}
	}
	SetStateTag(HBGameplayTags::State_Boss_WeakPointExposed, true);

	// 남은 시간이 더 길면 그대로 둔다 (타이머가 없으면 GetTimerRemaining은 -1).
	if (GetWorldTimerManager().GetTimerRemaining(WeakPointTimer) < Duration)
	{
		GetWorldTimerManager().SetTimer(WeakPointTimer, this, &AHBBossCharacter::CloseWeakPoints, Duration, false);
		UE_LOG(LogHBBoss, Log, TEXT("약점 열림: %.1f초"), Duration);
	}
}

void AHBBossCharacter::CloseWeakPoints()
{
	GetWorldTimerManager().ClearTimer(WeakPointTimer);
	for (AHBBossPart* Part : Parts)
	{
		if (IsValid(Part))
		{
			Part->SetExposed(false);
		}
	}
	if (HasStateTag(HBGameplayTags::State_Boss_WeakPointExposed))
	{
		SetStateTag(HBGameplayTags::State_Boss_WeakPointExposed, false);
		UE_LOG(LogHBBoss, Log, TEXT("약점 닫힘"));
	}
}

void AHBBossCharacter::HandlePartBroken(AHBBossPart* Part, const FHBDamageInfo& LastDamage)
{
	const FHBBossPartConfig* Config = BossData && Part ? BossData->FindPart(Part->GetPartId()) : nullptr;
	if (!HasAuthority() || bDefeated || !Config)
	{
		return;
	}

	UE_LOG(LogHBBoss, Log, TEXT("부위 파괴: %s (추가 피해 %.0f, 그로기 %.1f초)"),
		*Config->PartId.ToString(), Config->BreakBonusDamage, Config->StaggerDuration);

	if (!HasUnbrokenPart())
	{
		CloseWeakPoints();
	}

	FHBDamageInfo BonusDamage = LastDamage;
	BonusDamage.BaseDamage = Config->BreakBonusDamage;
	BonusDamage.HitZone = EHBHitZone::Body;
	ApplyDamage(BonusDamage);

	// 추가 피해로 처치됐으면 Stagger는 아무 일도 안 한다.
	Stagger(Config->StaggerDuration);
}

void AHBBossCharacter::Stagger(float Duration)
{
	if (!HasAuthority() || bDefeated || Duration <= 0.0f)
	{
		return;
	}

	SetStateTag(HBGameplayTags::State_Boss_Staggered, true);
	PatternComponent->CancelPattern();
	if (AAIController* AIController = Cast<AAIController>(GetController()))
	{
		if (UBrainComponent* Brain = AIController->GetBrainComponent())
		{
			Brain->StopLogic(TEXT("Stagger"));
		}
		AIController->StopMovement();
	}
	ExposeWeakPoints(Duration);

	if (GetWorldTimerManager().GetTimerRemaining(StaggerTimer) < Duration)
	{
		GetWorldTimerManager().SetTimer(StaggerTimer, this, &AHBBossCharacter::EndStagger, Duration, false);
	}
	UE_LOG(LogHBBoss, Log, TEXT("그로기 시작: %.1f초"), Duration);
}

void AHBBossCharacter::EndStagger()
{
	SetStateTag(HBGameplayTags::State_Boss_Staggered, false);
	if (const AAIController* AIController = Cast<AAIController>(GetController()))
	{
		if (UBrainComponent* Brain = AIController->GetBrainComponent())
		{
			Brain->RestartLogic();
		}
	}
	UE_LOG(LogHBBoss, Log, TEXT("그로기 끝"));
}

void AHBBossCharacter::OnStateTagChanged(FGameplayTag Tag, bool bEnabled)
{
	Super::OnStateTagChanged(Tag, bEnabled);

	if (Tag == HBGameplayTags::State_Boss_WeakPointExposed)
	{
		OnWeakPointExposedChanged.Broadcast(bEnabled);
	}
	else if (Tag == HBGameplayTags::State_Boss_Staggered)
	{
		if (StaggerMontage && !bDefeated)
		{
			if (bEnabled)
			{
				PlayAnimMontage(StaggerMontage);
			}
			else
			{
				StopAnimMontage(StaggerMontage);
			}
		}
		OnStaggeredChanged.Broadcast(bEnabled);
	}
	else if (Tag == HBGameplayTags::State_Boss_Phase2)
	{
		UE_LOG(LogHBBoss, Log, TEXT("[%s] 페이즈 변경 알림: %d"), *GetDebugStringForWorld(GetWorld()), GetCurrentPhase());
		OnPhaseChanged.Broadcast(GetCurrentPhase());
	}
}

// ---- 페이즈 ----

int32 AHBBossCharacter::GetCurrentPhase() const
{
	return HasStateTag(HBGameplayTags::State_Boss_Phase2) ? 2 : 1;
}

bool AHBBossCharacter::ShouldEnterPhase2() const
{
	if (!HasAuthority() || bDefeated || !BossData || BossData->Phase2HealthRatio <= 0.0f || GetCurrentPhase() != 1)
	{
		return false;
	}
	const float CurrentHP = HealthComponent->GetCurrentHP();
	return CurrentHP > 0.0f && CurrentHP <= HealthComponent->GetMaxHP() * BossData->Phase2HealthRatio;
}

void AHBBossCharacter::EnterPhase2()
{
	UE_LOG(LogHBBoss, Log, TEXT("페이즈 2 전환: %s HP %.0f / %.0f"),
		*GetName(), HealthComponent->GetCurrentHP(), HealthComponent->GetMaxHP());
	SetStateTag(HBGameplayTags::State_Boss_Phase2, true);
}

// ---- 대상 ----

void AHBBossCharacter::SetCurrentTarget(AActor* NewTarget)
{
	if (!HasAuthority() || CurrentTarget == NewTarget)
	{
		return;
	}

	UE_LOG(LogHBBoss, Log, TEXT("대상 변경: %s → %s"), *GetNameSafe(CurrentTarget), *GetNameSafe(NewTarget));
	CurrentTarget = NewTarget;
	OnRep_CurrentTarget();
}

void AHBBossCharacter::OnRep_CurrentTarget()
{
	OnTargetChanged.Broadcast(this, CurrentTarget);
}

// ---- 피해 · 처치 ----

bool AHBBossCharacter::CanTakeDamage() const
{
	return !bDefeated && !HasStateTag(HBGameplayTags::State_Boss_Invulnerable);
}

void AHBBossCharacter::ApplyDamage(const FHBDamageInfo& DamageInfo)
{
	if (!CanTakeDamage())
	{
		return;
	}

	Super::ApplyDamage(DamageInfo);

	// 이 피해로 처치됐으면 위에서 HandleHealthDepleted가 이미 끝났다(bDefeated). 그때는 전환하지 않는다.
	if (ShouldEnterPhase2())
	{
		EnterPhase2();
	}
}

void AHBBossCharacter::HandleHealthDepleted(const FHBDamageInfo& LastDamage)
{
	// 부모는 플레이어 다운 처리라 부르지 않는다.
	if (bDefeated)
	{
		return;
	}

	UE_LOG(LogHBBoss, Log, TEXT("보스 처치: %s (마지막 피해 %.0f, %s)"),
		*GetName(), LastDamage.BaseDamage, *GetNameSafe(LastDamage.InstigatorController));

	GetWorldTimerManager().ClearTimer(StaggerTimer);
	CloseWeakPoints();
	PatternComponent->CancelPattern();
	if (AAIController* AIController = Cast<AAIController>(GetController()))
	{
		if (UBrainComponent* Brain = AIController->GetBrainComponent())
		{
			Brain->StopLogic(TEXT("Boss defeated"));
		}
		AIController->StopMovement();
	}
	SetCurrentTarget(nullptr);

	// 도약 중에 처치되면 공중에 떠 있지 않게 바닥으로 내린다 (처치 뒤에는 이동이 꺼진다).
	if (GetCharacterMovement()->IsFalling())
	{
		// 보스 캡슐을 막는 것(바닥)만 찾는다. 자기 부위와 플레이어는 뺀다.
		FCollisionQueryParams Params(SCENE_QUERY_STAT(HBBossDefeatFloor), false, this);
		TArray<AActor*> AttachedActors;
		GetAttachedActors(AttachedActors);
		Params.AddIgnoredActors(AttachedActors);
		FCollisionResponseParams Responses;
		Responses.CollisionResponse.SetResponse(ECC_Pawn, ECR_Ignore);

		FHitResult Floor;
		const FVector Start = GetActorLocation();
		if (GetWorld()->LineTraceSingleByChannel(Floor, Start, Start - FVector(0.0, 0.0, 5000.0), GetCapsuleComponent()->GetCollisionObjectType(), Params, Responses))
		{
			SetActorLocation(Floor.ImpactPoint + FVector(0.0, 0.0, GetSimpleCollisionHalfHeight()), false, nullptr, ETeleportType::TeleportPhysics);
		}
	}

	bDefeated = true;
	OnRep_Defeated();
	SetLifeSpan(CorpseLifeSpan);

	if (AHBGameMode* HBGameMode = GetWorld()->GetAuthGameMode<AHBGameMode>())
	{
		HBGameMode->NotifyBossDefeated(this);
	}
}

void AHBBossCharacter::OnRep_Defeated()
{
	if (!bDefeated)
	{
		return;
	}
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (DefeatMontage)
	{
		GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		PlayAnimMontage(DefeatMontage);
		return;
	}
	GetMesh()->SetCollisionProfileName(TEXT("Ragdoll"));
	GetMesh()->SetSimulatePhysics(true);
}

// ---- TEMP(Test) ----

void AHBBossCharacter::DrawDebugInfo() const
{
#if ENABLE_DRAW_DEBUG
	const APlayerController* LocalController = GetWorld()->GetFirstPlayerController();
	AHUD* HUD = LocalController ? LocalController->GetHUD() : nullptr;
	if (!HUD || !CVarBossDebug.GetValueOnGameThread())
	{
		return;
	}

	const TCHAR* StateText = bDefeated ? TEXT("DEFEATED")
		: HasStateTag(HBGameplayTags::State_Boss_Staggered) ? TEXT("STAGGERED")
		: HasStateTag(HBGameplayTags::State_Boss_Attacking) ? TEXT("ATTACK")
		: HasStateTag(HBGameplayTags::State_Boss_WeakPointExposed) ? TEXT("WEAK POINT OPEN")
		: TEXT("CHASE");
	FString Text = FString::Printf(TEXT("HP %.0f / %.0f  PHASE %d\n%s"),
		HealthComponent->GetCurrentHP(), HealthComponent->GetMaxHP(), GetCurrentPhase(), StateText);
	for (const AHBBossPart* Part : Parts)
	{
		if (IsValid(Part) && !Part->IsBroken())
		{
			Text += FString::Printf(TEXT("\n%s %.0f"), *Part->GetPartId().ToString(), Part->GetHealthComponent()->GetCurrentHP());
		}
	}

	// DrawDebugString은 부를 때마다 글자를 새로 쌓아 겹쳐 보인다. HUD에 직접 넣으면 이 보스의 글자 하나를 갱신한다 (bSkipOverwriteCheck = false).
	const FVector Offset(0.0, 0.0, GetSimpleCollisionHalfHeight() + 60.0);
	HUD->AddDebugText(Text, const_cast<AHBBossCharacter*>(this), 0.3f, Offset, Offset, FColor::White, false, false, false, nullptr, 1.2f, true);
#endif
}
