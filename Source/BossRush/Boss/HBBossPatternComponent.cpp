#include "Boss/HBBossPatternComponent.h"
#include "BossRush.h"
#include "Boss/HBBossAIController.h"
#include "Boss/HBBossCharacter.h"
#include "Boss/HBBossDataAsset.h"
#include "Components/CapsuleComponent.h"
#include "Components/DecalComponent.h"
#include "Core/HBCharacterBase.h"
#include "Core/HBHealthComponent.h"
#include "Core/HBPlayerState.h"
#include "Engine/DataTable.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Interfaces/HBDamageable.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NavigationSystem.h"
#include "TimerManager.h"
#include "Types/HBGameplayTags.h"

namespace
{
	/** 이보다 짧게 막히는 돌진은 시작하지 않는다 (cm) */
	constexpr float MinChargeLength = 300.0f;

	/** 돌진·도약이 끝난 뒤 캡슐이 다시 플레이어를 막을 때까지 (초). 보스와 겹친 플레이어가 밀려날 틈을 준다 */
	constexpr float BlockPlayersDelay = 0.4f;

	/** 때린 순간 예고 바닥이 번쩍이는 시간 (초) */
	constexpr float HitFlashTime = 0.15f;

	/** 예고 데칼이 닿는 높이 (바닥 위아래로 각각, cm). 바닥이 조금 기울거나 울퉁불퉁해도 그려지게 한다 */
	constexpr float DecalHalfDepth = 100.0f;
}

UHBBossPatternComponent::UHBBossPatternComponent()
{
	// 돌진하거나 뛰거나 앞으로 튀어 나가는 동안만 틱을 켠다.
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	// Multicast RPC를 보내려면 컴포넌트도 복제되어야 한다.
	SetIsReplicatedByDefault(true);
}

void UHBBossPatternComponent::BeginPlay()
{
	Super::BeginPlay();

	// 이 컴포넌트가 정한 속도와 입력이 같은 프레임의 이동에 바로 쓰이게 한다. 순서가 반대면 프레임이 끊길 때 정한 거리를 넘어간다.
	if (AHBBossCharacter* Boss = GetBoss())
	{
		Boss->GetCharacterMovement()->AddTickPrerequisiteComponent(this);
	}
}

AHBBossCharacter* UHBBossPatternComponent::GetBoss() const
{
	return Cast<AHBBossCharacter>(GetOwner());
}

const FHBBossPatternRow* UHBBossPatternComponent::FindPatternRow(FName PatternId) const
{
	const AHBBossCharacter* Boss = GetBoss();
	const UHBBossDataAsset* BossData = Boss ? Boss->GetBossData() : nullptr;
	const UDataTable* Table = BossData ? BossData->PatternTable.Get() : nullptr;
	if (!Table || PatternId.IsNone())
	{
		return nullptr;
	}
	return Table->FindRow<FHBBossPatternRow>(PatternId, TEXT("BossPattern"), false);
}

FVector UHBBossPatternComponent::GetDirectionToTarget() const
{
	const AHBBossCharacter* Boss = GetBoss();
	if (const AActor* Target = Boss->GetCurrentTarget())
	{
		const FVector ToTarget = (Target->GetActorLocation() - Boss->GetActorLocation()).GetSafeNormal2D();
		if (!ToTarget.IsNearlyZero())
		{
			return ToTarget;
		}
	}
	return Boss->GetActorForwardVector();
}

// ---- 선택 (서버) ----

bool UHBBossPatternComponent::CanExecutePattern(FName PatternId) const
{
	const AHBBossCharacter* Boss = GetBoss();
	if (IsExecuting() || !FindPatternRow(PatternId) || Boss->HasStateTag(HBGameplayTags::State_Boss_Staggered))
	{
		return false;
	}
	const float* NextTime = NextAvailableTime.Find(PatternId);
	return !NextTime || GetWorld()->GetTimeSeconds() >= *NextTime || PatternId == ForcedPatternId;
}

void UHBBossPatternComponent::GetSelectablePatterns(TArray<FName>& OutPatternIds) const
{
	OutPatternIds.Reset();
	const AHBBossCharacter* Boss = GetBoss();
	const AActor* Target = Boss ? Boss->GetCurrentTarget() : nullptr;
	const UHBBossDataAsset* BossData = Boss ? Boss->GetBossData() : nullptr;
	const float Now = GetWorld()->GetTimeSeconds();
	if (!Target || !BossData || !BossData->PatternTable || IsExecuting() || Now < NextPatternTime)
	{
		return;
	}

	const float Distance = FVector::Dist2D(Boss->GetActorLocation(), Target->GetActorLocation());
	if (!ForcedPatternId.IsNone())
	{
		const FHBBossPatternRow* Row = FindPatternRow(ForcedPatternId);
		if (Row && Distance <= Row->MaxUseDistance && CanExecutePattern(ForcedPatternId))
		{
			OutPatternIds.Add(ForcedPatternId);
		}
		return;
	}

	for (const FName& PatternId : BossData->PatternTable->GetRowNames())
	{
		const FHBBossPatternRow* Row = FindPatternRow(PatternId);
		if (!Row || Row->SelectionWeight <= 0.0f || !CanExecutePattern(PatternId)
			|| Distance < Row->MinUseDistance || Distance > Row->MaxUseDistance
			|| (Row->Grade == EHBBossPatternGrade::Strong && Now < NextStrongPatternTime))
		{
			continue;
		}
		if (Row->Type == EHBBossPatternType::Charge && GetClearDistance(GetDirectionToTarget(), Row->ChargeDistance) < MinChargeLength)
		{
			continue;
		}
		OutPatternIds.Add(PatternId);
	}

	// 같은 공격이 이어지지 않게 한다. 그것밖에 없으면 그대로 쓴다.
	if (OutPatternIds.Num() > 1)
	{
		OutPatternIds.Remove(LastPatternId);
	}
}

bool UHBBossPatternComponent::HasSelectablePattern() const
{
	TArray<FName> PatternIds;
	GetSelectablePatterns(PatternIds);
	return !PatternIds.IsEmpty();
}

FName UHBBossPatternComponent::SelectPattern() const
{
	TArray<FName> PatternIds;
	GetSelectablePatterns(PatternIds);
	if (PatternIds.IsEmpty())
	{
		return NAME_None;
	}

	float TotalWeight = 0.0f;
	for (const FName& PatternId : PatternIds)
	{
		TotalWeight += FindPatternRow(PatternId)->SelectionWeight;
	}

	FName Selected = PatternIds.Last();
	float Roll = FMath::FRand() * TotalWeight;
	for (const FName& PatternId : PatternIds)
	{
		Roll -= FindPatternRow(PatternId)->SelectionWeight;
		if (Roll < 0.0f)
		{
			Selected = PatternId;
			break;
		}
	}

	const AHBBossCharacter* Boss = GetBoss();
	UE_LOG(LogHBBoss, Log, TEXT("패턴 선택: %s (거리 %.0f, 후보 %s)"), *Selected.ToString(),
		FVector::Dist2D(Boss->GetActorLocation(), Boss->GetCurrentTarget()->GetActorLocation()),
		*FString::JoinBy(PatternIds, TEXT(", "), [](const FName& PatternId) { return PatternId.ToString(); }));
	return Selected;
}

void UHBBossPatternComponent::SetForcedPattern(FName PatternId)
{
	if (!PatternId.IsNone() && !FindPatternRow(PatternId))
	{
		UE_LOG(LogHBBoss, Warning, TEXT("패턴 고정 안 함: %s 행이 없음"), *PatternId.ToString());
		return;
	}
	ForcedPatternId = PatternId;
	UE_LOG(LogHBBoss, Log, TEXT("패턴 고정: %s"), *PatternId.ToString());
}

float UHBBossPatternComponent::GetClearDistance(const FVector& Direction, float MaxDistance) const
{
	const FVector Start = GetBoss()->GetNavAgentLocation();
	FVector HitLocation = Start;
	if (UNavigationSystemV1::NavigationRaycast(GetWorld(), Start, Start + Direction * MaxDistance, HitLocation, nullptr, GetBoss()->GetController()))
	{
		return FVector::Dist2D(Start, HitLocation);
	}
	return MaxDistance;
}

// ---- 실행 (서버) ----

bool UHBBossPatternComponent::ExecutePattern(FName PatternId)
{
	AHBBossCharacter* Boss = GetBoss();
	if (!Boss || !Boss->HasAuthority() || !CanExecutePattern(PatternId))
	{
		return false;
	}

	const FHBBossPatternRow& Row = *FindPatternRow(PatternId);

	// 대상 쪽을 바라보고, 공격 범위를 지금 정한다. 예고 동안 범위는 움직이지 않으므로 플레이어는 밖으로 피할 수 있다.
	const FVector Direction = GetDirectionToTarget();
	Boss->SetActorRotation(Direction.Rotation());

	Current = FHBBossTelegraph();
	Current.PatternId = PatternId;
	Current.Direction = Direction;
	Current.Duration = Row.TelegraphTime;
	Current.Center = Boss->GetActorLocation();
	switch (Row.Type)
	{
	case EHBBossPatternType::Area:
		Current.Center = Boss->GetActorLocation() + Direction * Row.ForwardOffset;
		break;
	case EHBBossPatternType::Charge:
		Current.Length = GetClearDistance(Direction, Row.ChargeDistance);
		break;
	case EHBBossPatternType::Leap:
		// 때릴 자리는 꼭대기에서 정한다 (AimLeap).
		break;
	}

	LastPatternId = PatternId;
	Boss->SetStateTag(HBGameplayTags::State_Boss_Attacking, true);

	if (Row.Type == EHBBossPatternType::Leap)
	{
		Stage = EStage::Leap;
		LeapAimTime = -1.0f;
		Multicast_PlayMontage(PatternId, Row.LeapWindupTime + Row.LeapRiseTime + Row.TelegraphTime);
		GetWorld()->GetTimerManager().SetTimer(StageTimer, this, &UHBBossPatternComponent::BeginLeap, FMath::Max(Row.LeapWindupTime, KINDA_SMALL_NUMBER), false);
		return true;
	}

	Stage = EStage::Telegraph;
	Multicast_PlayMontage(PatternId, Row.TelegraphTime);
	BeginTelegraph(Row);
	if (Row.Type == EHBBossPatternType::Area && Row.LungeDistance > 0.0f)
	{
		GetWorld()->GetTimerManager().SetTimer(MoveTimer, this, &UHBBossPatternComponent::BeginLunge, FMath::Max(Row.TelegraphTime - Row.LungeTime, KINDA_SMALL_NUMBER), false);
	}
	return true;
}

void UHBBossPatternComponent::BeginTelegraph(const FHBBossPatternRow& Row)
{
	Multicast_PlayTelegraph(Current);
	UE_LOG(LogHBBoss, Log, TEXT("예고 시작: %s %.2f초, 반지름 %.0f, 대상 %s"),
		*Current.PatternId.ToString(), Row.TelegraphTime, Row.Range, *GetNameSafe(GetBoss()->GetCurrentTarget()));
	GetWorld()->GetTimerManager().SetTimer(StageTimer, this, &UHBBossPatternComponent::EndTelegraph, FMath::Max(Row.TelegraphTime, KINDA_SMALL_NUMBER), false);
}

void UHBBossPatternComponent::BeginLeap()
{
	AHBBossCharacter* Boss = GetBoss();
	const FHBBossPatternRow* Row = FindPatternRow(Current.PatternId);
	if (!Boss || !Row)
	{
		FinishPattern(false);
		return;
	}

	LeapStart = Boss->GetActorLocation();
	LeapStartTime = GetWorld()->GetTimeSeconds();

	// 천장이 낮으면 부딪히지 않는 높이까지만 오른다.
	LeapHeight = Row->LeapHeight;
	const UCapsuleComponent* Capsule = Boss->GetCapsuleComponent();
	FHitResult Ceiling;
	if (GetWorld()->SweepSingleByObjectType(Ceiling, LeapStart, LeapStart + FVector(0.0, 0.0, LeapHeight), FQuat::Identity,
		FCollisionObjectQueryParams(ECC_WorldStatic), Capsule->GetCollisionShape(-5.0f), FCollisionQueryParams(SCENE_QUERY_STAT(HBBossLeapCeiling), false, Boss)))
	{
		LeapHeight = Ceiling.Distance;
	}

	// 중력 없이 TickLeap이 정한 길을 그대로 따라간다. 이동 모드와 속도는 클라이언트에 복제된다.
	bMovementChanged = true;
	Multicast_SetPassThroughPlayers(true);
	UCharacterMovementComponent* Movement = Boss->GetCharacterMovement();
	Movement->StopMovementImmediately();
	Movement->SetMovementMode(MOVE_Flying);
	SetComponentTickEnabled(true);

	GetWorld()->GetTimerManager().SetTimer(StageTimer, this, &UHBBossPatternComponent::AimLeap, FMath::Max(Row->LeapRiseTime, KINDA_SMALL_NUMBER), false);
}

void UHBBossPatternComponent::AimLeap()
{
	AHBBossCharacter* Boss = GetBoss();
	const FHBBossPatternRow* Row = FindPatternRow(Current.PatternId);
	if (!Boss || !Row)
	{
		FinishPattern(false);
		return;
	}

	// 쫓던 대상과 상관없이 닿는 거리의 살아 있는 플레이어 중 무작위로 노린다. 모두 멀면 가장 가까운 쪽으로 최대 거리만큼 간다.
	const AActor* Target = nullptr;
	if (const AHBBossAIController* BossController = Cast<AHBBossAIController>(Boss->GetController()))
	{
		Target = BossController->FindRandomAlivePlayer(Row->MaxUseDistance);
		if (!Target)
		{
			Target = BossController->FindNearestAlivePlayer();
		}
	}

	// 대상이 없거나 보스가 설 수 없는 자리면 뛰어오른 자리로 내려온다.
	Current.Center = LeapStart;
	Current.Direction = Boss->GetActorForwardVector();
	if (Target)
	{
		const FVector ToTarget = (Target->GetActorLocation() - LeapStart).GetSafeNormal2D();
		if (!ToTarget.IsNearlyZero())
		{
			Current.Direction = ToTarget;
		}
		const FVector HalfHeight(0.0, 0.0, Boss->GetSimpleCollisionHalfHeight());
		const float Distance = FMath::Min(FVector::Dist2D(LeapStart, Target->GetActorLocation()), Row->MaxUseDistance);
		const FVector Goal = LeapStart - HalfHeight + Current.Direction * Distance;
		FNavLocation NavLocation;
		const UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
		if (NavSystem && NavSystem->ProjectPointToNavigation(Goal, NavLocation, FVector(200.0, 200.0, 400.0)))
		{
			Current.Center = NavLocation.Location + HalfHeight;
		}
	}
	Boss->SetActorRotation(Current.Direction.Rotation());

	UE_LOG(LogHBBoss, Log, TEXT("도약 대상: %s"), *GetNameSafe(Target));
	LeapAimTime = GetWorld()->GetTimeSeconds();
	BeginTelegraph(*Row);
}

void UHBBossPatternComponent::TickLeap(float DeltaTime)
{
	AHBBossCharacter* Boss = GetBoss();
	const FHBBossPatternRow* Row = FindPatternRow(Current.PatternId);
	if (!Boss || !Row || DeltaTime <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	// 이번 프레임이 끝날 때 있어야 할 자리를 구하고, 거기까지 가는 속도를 낸다. 프레임이 끊겨도 길에서 벗어나지 않는다.
	const float Now = GetWorld()->GetTimeSeconds();
	FVector Goal;
	if (LeapAimTime < 0.0f)
	{
		// 상승: 빠르게 솟구쳤다가 꼭대기에서 느려진다.
		const float Alpha = FMath::Clamp((Now - LeapStartTime) / FMath::Max(Row->LeapRiseTime, 0.05f), 0.0f, 1.0f);
		Goal = LeapStart + FVector(0.0, 0.0, LeapHeight * (1.0f - FMath::Square(1.0f - Alpha)));
	}
	else
	{
		// 대상 자리 위로 옮겨 간 뒤, 마지막 LeapFallTime 동안 점점 빠르게 내려찍는다.
		const float Elapsed = Now - LeapAimTime;
		const float FallTime = FMath::Clamp(Row->LeapFallTime, 0.05f, FMath::Max(Row->TelegraphTime, 0.05f));
		const float HoverTime = Row->TelegraphTime - FallTime;
		const float MoveAlpha = HoverTime > 0.0f ? FMath::Clamp(Elapsed / HoverTime, 0.0f, 1.0f) : 1.0f;
		const float FallAlpha = FMath::Clamp((Elapsed - HoverTime) / FallTime, 0.0f, 1.0f);
		Goal = FMath::InterpEaseInOut(LeapStart, FVector(Current.Center), MoveAlpha, 2.0f);
		Goal.Z += LeapHeight * (1.0f - FMath::Square(FallAlpha));
	}

	UCharacterMovementComponent* Movement = Boss->GetCharacterMovement();
	Movement->Velocity = (Goal - Boss->GetActorLocation()) / DeltaTime;
	Movement->MaxFlySpeed = FMath::Max(Movement->Velocity.Size(), 1.0f);
}

void UHBBossPatternComponent::BeginLunge()
{
	AHBBossCharacter* Boss = GetBoss();
	const FHBBossPatternRow* Row = FindPatternRow(Current.PatternId);
	if (!Boss || !Row)
	{
		return;
	}

	// 돌진과 달리 캡슐이 플레이어를 계속 막는다. 바짝 붙은 플레이어 앞에서는 거의 나가지 않지만, 그때는 이미 머리가 닿는 거리다.
	// 멈추는 것은 판정 뒤 RestoreMovement가 한다.
	LungeStart = Boss->GetActorLocation();
	LungeLength = GetClearDistance(Current.Direction, Row->LungeDistance);
	LungeSpeed = LungeLength / FMath::Max(Row->LungeTime, 0.05f);

	bMovementChanged = true;
	UCharacterMovementComponent* Movement = Boss->GetCharacterMovement();
	Movement->MaxWalkSpeed = LungeSpeed;
	Movement->Velocity = Current.Direction * LungeSpeed;
	SetComponentTickEnabled(true);
}

void UHBBossPatternComponent::TickLunge(float DeltaTime)
{
	AHBBossCharacter* Boss = GetBoss();
	UCharacterMovementComponent* Movement = Boss->GetCharacterMovement();

	// 프레임이 낮아도 정한 거리를 넘지 않게, 남은 거리만큼만 속도를 낸다.
	const float Left = LungeLength - FVector::Dist2D(LungeStart, Boss->GetActorLocation());
	if (Left <= 1.0f)
	{
		Movement->StopMovementImmediately();
		SetComponentTickEnabled(false);
		return;
	}
	const float Speed = FMath::Min(LungeSpeed, Left / FMath::Max(DeltaTime, KINDA_SMALL_NUMBER));
	Movement->MaxWalkSpeed = Speed;
	Movement->Velocity = Current.Direction * Speed;
	Boss->AddMovementInput(Current.Direction);
}

void UHBBossPatternComponent::EndTelegraph()
{
	AHBBossCharacter* Boss = GetBoss();
	const FHBBossPatternRow* Row = FindPatternRow(Current.PatternId);
	if (!Boss || !Row)
	{
		FinishPattern(false);
		return;
	}

	if (Row->Type != EHBBossPatternType::Charge)
	{
		if (Row->Type == EHBBossPatternType::Leap)
		{
			// 프레임이 끊겨 덜 내려왔어도 예고한 자리에서 때린다.
			Boss->SetActorLocation(Current.Center, false, nullptr, ETeleportType::TeleportPhysics);
		}
		PerformHit();
		return;
	}

	Stage = EStage::Charge;
	ChargeTravelled = 0.0f;
	ChargeElapsed = 0.0f;
	ChargeLastLocation = Boss->GetActorLocation();
	ChargeHitActors.Reset();

	bMovementChanged = true;
	Multicast_SetPassThroughPlayers(true);
	UCharacterMovementComponent* Movement = Boss->GetCharacterMovement();
	Movement->MaxWalkSpeed = Row->ChargeSpeed;
	Movement->Velocity = Current.Direction * Row->ChargeSpeed;
	SetComponentTickEnabled(true);
	UE_LOG(LogHBBoss, Log, TEXT("돌진 시작: %.0fcm"), Current.Length);
}

void UHBBossPatternComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (Stage == EStage::Charge)
	{
		TickCharge(DeltaTime);
	}
	else if (Stage == EStage::Leap)
	{
		TickLeap(DeltaTime);
	}
	else if (Stage == EStage::Telegraph)
	{
		// 튀어 나가는 중 (예고 중에 틱이 켜지는 것은 BeginLunge뿐이다)
		TickLunge(DeltaTime);
	}
}

void UHBBossPatternComponent::TickCharge(float DeltaTime)
{
	AHBBossCharacter* Boss = GetBoss();
	const FHBBossPatternRow* Row = FindPatternRow(Current.PatternId);
	if (!Boss || !Row)
	{
		FinishPattern(false);
		return;
	}

	// 지난 틱부터 지나온 길을 훑는다. 프레임이 낮아도 건너뛰지 않는다.
	const FVector Location = Boss->GetActorLocation();
	TArray<FHitResult> Hits;
	GetWorld()->SweepMultiByObjectType(Hits, ChargeLastLocation, Location, FQuat::Identity,
		FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(Row->Range),
		FCollisionQueryParams(SCENE_QUERY_STAT(HBBossCharge), false, Boss));
	for (const FHitResult& Hit : Hits)
	{
		AActor* Target = Hit.GetActor();
		// 길 밖에 있으면 아직 맞지 않은 것으로 둔다. 나중에 길 안으로 들어와 부딪히면 그때 맞는다.
		if (!Target || ChargeHitActors.Contains(Target) || !IsInsideHitArea(Target->GetActorLocation(), *Row))
		{
			continue;
		}
		ChargeHitActors.Add(Target);
		if (HitPlayer(Target, *Row, Location))
		{
			Multicast_PlayHit(Current.PatternId, Target->GetActorLocation());
		}
	}

	const float Moved = FVector::Dist2D(ChargeLastLocation, Location);
	ChargeTravelled += Moved;
	ChargeElapsed += DeltaTime;
	ChargeLastLocation = Location;

	// 도착했거나, 벽에 막혔거나(속도가 크게 줄어듦), 예상 시간을 넘기면 끝낸다.
	const bool bArrived = ChargeTravelled >= Current.Length;
	const bool bBlocked = ChargeElapsed > 0.2f && Boss->GetVelocity().Size2D() < Row->ChargeSpeed * 0.3f;
	const bool bTimedOut = ChargeElapsed > Current.Length / Row->ChargeSpeed + 1.0f;
	if (bArrived || bBlocked || bTimedOut)
	{
		UE_LOG(LogHBBoss, Log, TEXT("돌진 끝: %.0fcm%s, 맞은 대상 %d"), ChargeTravelled, bArrived ? TEXT("") : TEXT(" (막힘)"), ChargeHitActors.Num());
		BeginRecovery();
		return;
	}
	Boss->AddMovementInput(Current.Direction);
}

bool UHBBossPatternComponent::IsInsideHitArea(const FVector& Location, const FHBBossPatternRow& Row) const
{
	const float Inset = GetBoss()->GetBossData()->HitInset;
	const FVector2D Direction(Current.Direction.X, Current.Direction.Y);
	const FVector2D Offset(Location.X - Current.Center.X, Location.Y - Current.Center.Y);

	if (Row.Type == EHBBossPatternType::Charge)
	{
		// 예고 길 (바닥 데칼과 같은 직사각형): 앞으로 Length + Range, 좌우로 Range
		const double Along = Offset | Direction;
		const double Side = FMath::Abs(FVector2D::CrossProduct(Direction, Offset));
		return Along >= 0.0 && Along <= Current.Length + Row.Range - Inset && Side <= Row.Range - Inset;
	}

	if (Offset.Size() > Row.Range - Inset)
	{
		return false;
	}
	if (Row.Type == EHBBossPatternType::Leap || Row.HitAngle >= 360.0f)
	{
		return true;
	}

	// 부채꼴: 꼭짓점을 앞으로 옮기면 양쪽 변이 똑같이 Inset만큼 안쪽으로 들어온다.
	const double HalfAngle = FMath::DegreesToRadians(Row.HitAngle * 0.5);
	const FVector2D FromApex = Offset - Direction * (Inset / FMath::Max(FMath::Sin(HalfAngle), 0.1));
	return (FromApex.GetSafeNormal() | Direction) >= FMath::Cos(HalfAngle);
}

bool UHBBossPatternComponent::HitPlayer(AActor* Target, const FHBBossPatternRow& Row, const FVector& KnockbackOrigin)
{
	// 보스 공격은 플레이어만 맞는다 (잡몹은 5주차에 같은 Pawn 채널을 쓸 수 있음).
	APawn* Pawn = Cast<APawn>(Target);
	IHBDamageable* Damageable = Cast<IHBDamageable>(Target);
	if (!Pawn || !Pawn->IsPlayerControlled() || !Damageable)
	{
		return false;
	}
	// 다운된 플레이어는 때리거나 밀지 않는다 (소생 중에 밀려나지 않게).
	const AHBPlayerState* PlayerState = Pawn->GetPlayerState<AHBPlayerState>();
	if (PlayerState && PlayerState->GetLifeState() != EHBPlayerLifeState::Alive)
	{
		return false;
	}

	AHBBossCharacter* Boss = GetBoss();
	FHBDamageInfo DamageInfo;
	DamageInfo.BaseDamage = Row.Damage;
	DamageInfo.HitZone = EHBHitZone::Body;
	DamageInfo.DamageType = EHBDamageType::Explosive;
	DamageInfo.DamageCauser = Boss;
	DamageInfo.InstigatorController = Boss->GetController();
	Damageable->ApplyDamage(DamageInfo);

	AHBCharacterBase* Character = Cast<AHBCharacterBase>(Pawn);
	if (Character && Row.KnockbackSpeed > 0.0f)
	{
		FVector Away = (Character->GetActorLocation() - KnockbackOrigin).GetSafeNormal2D();
		if (Away.IsNearlyZero())
		{
			Away = Current.Direction;
		}
		Character->LaunchCharacter(Away * Row.KnockbackSpeed + FVector(0.0, 0.0, Row.KnockbackSpeed * 0.4), true, true);
	}

	const UHBHealthComponent* Health = Character ? Character->GetHealthComponent() : nullptr;
	UE_LOG(LogHBBoss, Log, TEXT("명중: %s → %s 피해 %.0f, HP %.0f / %.0f"),
		*Current.PatternId.ToString(), *Pawn->GetName(), Row.Damage,
		Health ? Health->GetCurrentHP() : -1.0f, Health ? Health->GetMaxHP() : -1.0f);
	return true;
}

void UHBBossPatternComponent::PerformHit()
{
	AHBBossCharacter* Boss = GetBoss();
	const FHBBossPatternRow& Row = *FindPatternRow(Current.PatternId);
	Multicast_PlayHit(Current.PatternId, Current.Center);

	// 플레이어 캡슐은 Pawn 오브젝트 채널이다. 같은 액터의 여러 컴포넌트가 걸려도 한 번만 맞게 모은다.
	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(HBBossPatternHit), false, Boss);
	GetWorld()->OverlapMultiByObjectType(Overlaps, Current.Center, FQuat::Identity,
		FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(Row.Range), Params);

	TSet<AActor*> Checked;
	int32 HitCount = 0;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Target = Overlap.GetActor();
		if (!Target || Checked.Contains(Target))
		{
			continue;
		}
		Checked.Add(Target);

		// 오버랩은 몸이 스치기만 해도 걸리므로, 몸 중심이 예고 범위 안에 있는지 다시 본다.
		if (!IsInsideHitArea(Target->GetActorLocation(), Row))
		{
			continue;
		}
		// 밀어내는 방향은 보스 기준이다. 판정 중심이 보스 앞에 있으면(ForwardOffset) 붙어 있는 플레이어가 보스 쪽으로 밀릴 수 있다.
		HitCount += HitPlayer(Target, Row, Boss->GetActorLocation()) ? 1 : 0;
	}
	if (HitCount == 0)
	{
		UE_LOG(LogHBBoss, Log, TEXT("빗나감: %s (범위 안 플레이어 없음)"), *Current.PatternId.ToString());
	}
	BeginRecovery();
}

void UHBBossPatternComponent::BeginRecovery()
{
	AHBBossCharacter* Boss = GetBoss();
	const FHBBossPatternRow& Row = *FindPatternRow(Current.PatternId);
	const float Now = GetWorld()->GetTimeSeconds();

	Stage = EStage::Recovery;
	RestoreMovement();
	Boss->SetStateTag(HBGameplayTags::State_Boss_Attacking, false);

	NextAvailableTime.Add(Current.PatternId, Now + Row.Cooldown);
	if (Row.Grade == EHBBossPatternGrade::Strong)
	{
		NextStrongPatternTime = Now + Boss->GetBossData()->StrongPatternInterval;
	}

	GetWorld()->GetTimerManager().SetTimer(StageTimer, FTimerDelegate::CreateUObject(this, &UHBBossPatternComponent::FinishPattern, true),
		FMath::Max(Row.RecoveryTime, KINDA_SMALL_NUMBER), false);

	// 이 공격으로 전멸했으면 GameMode가 보스 제거를 예약해 둔 상태다(LifeSpan). 사라질 보스의 약점은 열지 않는다.
	if (Row.bExposesWeakPoint && Boss->GetLifeSpan() <= 0.0f)
	{
		Boss->ExposeWeakPoints(Boss->GetBossData()->WeakPointExposeDuration);
	}
}

void UHBBossPatternComponent::RestoreMovement()
{
	SetComponentTickEnabled(false);
	AHBBossCharacter* Boss = GetBoss();
	if (!bMovementChanged || !Boss)
	{
		return;
	}
	bMovementChanged = false;

	UCharacterMovementComponent* Movement = Boss->GetCharacterMovement();
	Movement->MaxWalkSpeed = Boss->GetBossData()->MoveSpeed;
	Movement->Velocity = FVector(0.0, 0.0, FMath::Min(Movement->Velocity.Z, 0.0));
	if (Movement->IsFlying())
	{
		// 바닥에 닿아 있으면 바로 걷기로 바뀌고, 공중에서 취소됐으면 떨어진다.
		Movement->SetMovementMode(MOVE_Falling);
	}
	Multicast_SetPassThroughPlayers(false);
}

void UHBBossPatternComponent::CancelPattern()
{
	if (!IsExecuting())
	{
		return;
	}
	UE_LOG(LogHBBoss, Log, TEXT("패턴 취소: %s"), *Current.PatternId.ToString());
	Multicast_CancelTelegraph(Current.PatternId);
	FinishPattern(false);
}

void UHBBossPatternComponent::FinishPattern(bool bCompleted)
{
	GetWorld()->GetTimerManager().ClearTimer(StageTimer);
	GetWorld()->GetTimerManager().ClearTimer(MoveTimer);
	RestoreMovement();

	Stage = EStage::None;
	if (AHBBossCharacter* Boss = GetBoss())
	{
		Boss->SetStateTag(HBGameplayTags::State_Boss_Attacking, false);
		NextPatternTime = GetWorld()->GetTimeSeconds() + (Boss->GetBossData() ? Boss->GetBossData()->PatternInterval : 0.0f);
	}
	OnPatternFinished.Broadcast(Current.PatternId, bCompleted);
}

// ---- 모든 머신 ----

void UHBBossPatternComponent::Multicast_SetPassThroughPlayers_Implementation(bool bPassThrough)
{
	AHBBossCharacter* Boss = GetBoss();
	if (!Boss)
	{
		return;
	}

	FTimerManager& TimerManager = GetWorld()->GetTimerManager();
	if (bPassThrough)
	{
		TimerManager.ClearTimer(BlockPlayersTimer);
		Boss->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	}
	else
	{
		TimerManager.SetTimer(BlockPlayersTimer, this, &UHBBossPatternComponent::BlockPlayers, BlockPlayersDelay, false);
	}
}

void UHBBossPatternComponent::BlockPlayers()
{
	if (AHBBossCharacter* Boss = GetBoss())
	{
		Boss->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	}
}

void UHBBossPatternComponent::Multicast_PlayMontage_Implementation(FName PatternId, float TimeToHit)
{
	const FHBBossPatternRow* Row = FindPatternRow(PatternId);
	AHBBossCharacter* Boss = GetBoss();
	if (Row && Row->Montage && Boss)
	{
		const bool bMatchHit = Row->MontageHitTime > 0.0f && TimeToHit > 0.0f;
		Boss->PlayAnimMontage(Row->Montage, bMatchHit ? Row->MontageHitTime / TimeToHit : 1.0f);
	}
}

void UHBBossPatternComponent::Multicast_PlayTelegraph_Implementation(const FHBBossTelegraph& Telegraph)
{
	const FHBBossPatternRow* Row = FindPatternRow(Telegraph.PatternId);
	if (!Row)
	{
		return;
	}

	ShowTelegraphDecal(Telegraph, *Row);
	OnPatternTelegraph.Broadcast(Telegraph, *Row);
}

void UHBBossPatternComponent::Multicast_PlayHit_Implementation(FName PatternId, FVector_NetQuantize Center)
{
	// 때린 순간 잠깐 번쩍인 뒤 지운다. 돌진은 달리는 동안 여러 번 불리므로 길을 그대로 둔다.
	const FHBBossPatternRow* Row = FindPatternRow(PatternId);
	if (Row && Row->Type != EHBBossPatternType::Charge && TelegraphDecal && TelegraphDecalMaterial)
	{
		TelegraphDecalMaterial->SetScalarParameterValue(TEXT("Fill"), 1.0f);
		TelegraphDecalMaterial->SetScalarParameterValue(TEXT("Flash"), 1.0f);
		DecalFillTime = 0.0f;
		DecalLifeTime = GetWorld()->GetTimeSeconds() - DecalStartTime + HitFlashTime;
	}
	OnPatternHit.Broadcast(PatternId, Center);
}

void UHBBossPatternComponent::Multicast_CancelTelegraph_Implementation(FName PatternId)
{
	HideTelegraphDecal();

	const FHBBossPatternRow* Row = FindPatternRow(PatternId);
	AHBBossCharacter* Boss = GetBoss();
	if (Row && Row->Montage && Boss)
	{
		Boss->StopAnimMontage(Row->Montage);
	}
	OnPatternTelegraphCanceled.Broadcast(PatternId);
}

void UHBBossPatternComponent::ShowTelegraphDecal(const FHBBossTelegraph& Telegraph, const FHBBossPatternRow& Row)
{
	HideTelegraphDecal();
	const AHBBossCharacter* Boss = GetBoss();
	const UHBBossDataAsset* BossData = Boss ? Boss->GetBossData() : nullptr;
	if (!BossData || !BossData->TelegraphMaterial || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	// 판정(IsInsideHitArea)과 같은 모양: Charge는 직사각형, 나머지는 원·부채꼴.
	const bool bLane = Row.Type == EHBBossPatternType::Charge;
	const FVector Direction = FVector(Telegraph.Direction).GetSafeNormal2D();
	const float HalfLength = bLane ? (Telegraph.Length + Row.Range) * 0.5f : Row.Range;
	// 중심은 캡슐 가운데 높이이므로 바닥으로 내린다.
	FVector Location = Telegraph.Center - FVector(0.0, 0.0, Boss->GetSimpleCollisionHalfHeight());
	if (bLane)
	{
		Location += Direction * HalfLength;
	}

	// 데칼의 X는 비추는 방향(아래), Y는 공격 방향, Z는 좌우다.
	const FRotator Rotation = FRotationMatrix::MakeFromXY(FVector::DownVector, Direction).Rotator();
	TelegraphDecal = UGameplayStatics::SpawnDecalAtLocation(this, BossData->TelegraphMaterial, FVector(DecalHalfDepth, HalfLength, Row.Range), Location, Rotation);
	if (!TelegraphDecal)
	{
		return;
	}
	TelegraphDecal->SetFadeScreenSize(0.0f);
	TelegraphDecalMaterial = TelegraphDecal->CreateDynamicMaterialInstance();
	TelegraphDecalMaterial->SetScalarParameterValue(TEXT("Lane"), bLane ? 1.0f : 0.0f);
	TelegraphDecalMaterial->SetScalarParameterValue(TEXT("HalfLength"), HalfLength);
	TelegraphDecalMaterial->SetScalarParameterValue(TEXT("HalfWidth"), Row.Range);
	TelegraphDecalMaterial->SetScalarParameterValue(TEXT("HalfAngle"), Row.Type == EHBBossPatternType::Area ? Row.HitAngle * 0.5f : 180.0f);

	DecalStartTime = GetWorld()->GetTimeSeconds();
	DecalFillTime = Telegraph.Duration;
	// 돌진 길은 달리는 동안에도 위험하므로 끝까지 도착할 때까지 남긴다. 나머지는 판정(Multicast_PlayHit)이 지우고, 여기 시간은 안전장치다.
	DecalLifeTime = Telegraph.Duration + (bLane ? Telegraph.Length / FMath::Max(Row.ChargeSpeed, 1.0f) : 0.5f);

	FTimerManagerTimerParameters Params;
	Params.bLoop = true;
	Params.bMaxOncePerFrame = true;
	Params.FirstDelay = 0.0f;
	GetWorld()->GetTimerManager().SetTimer(DecalTimer, this, &UHBBossPatternComponent::UpdateTelegraphDecal, 0.001f, Params);
}

void UHBBossPatternComponent::UpdateTelegraphDecal()
{
	const float Elapsed = GetWorld()->GetTimeSeconds() - DecalStartTime;
	if (!TelegraphDecal || !TelegraphDecalMaterial || Elapsed > DecalLifeTime)
	{
		HideTelegraphDecal();
		return;
	}
	TelegraphDecalMaterial->SetScalarParameterValue(TEXT("Fill"), DecalFillTime > 0.0f ? FMath::Min(Elapsed / DecalFillTime, 1.0f) : 1.0f);
}

void UHBBossPatternComponent::HideTelegraphDecal()
{
	GetWorld()->GetTimerManager().ClearTimer(DecalTimer);
	if (TelegraphDecal)
	{
		TelegraphDecal->DestroyComponent();
	}
	TelegraphDecal = nullptr;
	TelegraphDecalMaterial = nullptr;
}

void UHBBossPatternComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 데칼은 보스가 아니라 월드에 붙어 있으므로 보스가 사라질 때 직접 지운다.
	HideTelegraphDecal();
	Super::EndPlay(EndPlayReason);
}