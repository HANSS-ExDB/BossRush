#include "Boss/HBBossPart.h"
#include "BossRush.h"
#include "Boss/HBBossCharacter.h"
#include "Boss/HBBossDataAsset.h"
#include "Components/StaticMeshComponent.h"
#include "Core/HBHealthComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

AHBBossPart::AHBBossPart()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	// 보스 체력바·부위 표시가 거리와 상관없이 맞아야 하므로 항상 복제한다.
	bAlwaysRelevant = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	// EnemyMesh: 무기 트레이스만 막는다. 이동과 카메라에는 걸리지 않는다.
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(SceneRoot);
	Mesh->SetCollisionProfileName(TEXT("EnemyMesh"));
	Mesh->SetCanEverAffectNavigation(false);

	BrokenMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BrokenMesh"));
	BrokenMesh->SetupAttachment(SceneRoot);
	BrokenMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BrokenMesh->SetCanEverAffectNavigation(false);
	BrokenMesh->SetVisibility(false);

	HealthComponent = CreateDefaultSubobject<UHBHealthComponent>(TEXT("HealthComponent"));
}

void AHBBossPart::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AHBBossPart, PartId);
	DOREPLIFETIME(AHBBossPart, PartState);
}

AHBBossCharacter* AHBBossPart::GetBoss() const
{
	return Cast<AHBBossCharacter>(GetOwner());
}

void AHBBossPart::BeginPlay()
{
	Super::BeginPlay();

	DynamicMaterial = Mesh->CreateAndSetMaterialInstanceDynamic(0);
	if (HasAuthority())
	{
		HealthComponent->OnHealthDepleted.AddDynamic(this, &AHBBossPart::HandlePartDepleted);
	}

	if (IsBroken())
	{
		// 이미 파괴된 뒤에 접속한 클라이언트: 떨어지는 연출 없이 숨긴다.
		HideMesh();
		BrokenMesh->SetVisibility(true);
	}
	else
	{
		RefreshVisual();
	}
}

void AHBBossPart::InitializePart(const FHBBossPartConfig& Config)
{
	if (HasAuthority())
	{
		PartId = Config.PartId;
		HealthComponent->SetHealth(Config.MaxHP, Config.MaxHP);
	}
}

void AHBBossPart::SetExposed(bool bExposed)
{
	if (!IsBroken())
	{
		SetPartState(bExposed ? EHBBossPartState::Exposed : EHBBossPartState::Closed);
	}
}

void AHBBossPart::SetPartState(EHBBossPartState NewState)
{
	if (HasAuthority() && PartState != NewState)
	{
		PartState = NewState;
		OnRep_PartState();
	}
}

void AHBBossPart::OnRep_PartState()
{
	// 첫 복제는 BeginPlay 전에 온다. 그때의 모습은 BeginPlay에서 맞춘다.
	if (!HasActorBegunPlay())
	{
		return;
	}

	RefreshVisual();
	OnPartStateChanged(PartState);
	if (IsBroken())
	{
		if (AHBBossCharacter* Boss = GetBoss())
		{
			Boss->OnPartBroken.Broadcast(Boss, this);
		}
	}
}

void AHBBossPart::ApplyDamage(const FHBDamageInfo& DamageInfo)
{
	AHBBossCharacter* Boss = GetBoss();
	if (!HasAuthority() || !Boss || IsBroken() || !Boss->CanTakeDamage())
	{
		return;
	}

	// 무기가 판정한 부위 대신 열림 여부로 정한다 (약점 배율은 보스가 약점을 열었을 때만).
	const bool bExposed = PartState == EHBBossPartState::Exposed;
	FHBDamageInfo PartDamage = DamageInfo;
	PartDamage.HitZone = bExposed ? EHBHitZone::WeakPoint : EHBHitZone::Body;

	Boss->ApplyDamage(PartDamage);
	if (bExposed && !Boss->IsDefeated())
	{
		HealthComponent->ApplyDamage(PartDamage);
	}
}

void AHBBossPart::HandlePartDepleted(const FHBDamageInfo& LastDamage)
{
	SetPartState(EHBBossPartState::Broken);
	if (AHBBossCharacter* Boss = GetBoss())
	{
		Boss->HandlePartBroken(this, LastDamage);
	}
}

void AHBBossPart::RefreshVisual()
{
	if (DynamicMaterial)
	{
		DynamicMaterial->SetVectorParameterValue(ColorParameterName,
			PartState == EHBBossPartState::Exposed ? ExposedColor : ClosedColor);
	}

	if (IsBroken())
	{
		// 바닥·벽에만 부딪히는 조각으로 바꿔 떨어뜨린다. 각 머신이 따로 계산하므로 위치는 화면마다 조금 다를 수 있다.
		Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Mesh->SetCollisionObjectType(ECC_PhysicsBody);
		Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
		Mesh->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
		Mesh->SetSimulatePhysics(true);
		BrokenMesh->SetVisibility(true);
		const FVector Outward = GetOwner() ? (GetActorLocation() - GetOwner()->GetActorLocation()).GetSafeNormal2D() : FVector::ZeroVector;
		Mesh->AddImpulse(Outward * 300.0 + FVector(0.0, 0.0, 350.0), NAME_None, true);

		FTimerHandle DebrisTimer;
		GetWorldTimerManager().SetTimer(DebrisTimer, this, &AHBBossPart::HideMesh, DebrisLifeTime, false);
	}
}

void AHBBossPart::HideMesh()
{
	Mesh->SetSimulatePhysics(false);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetVisibility(false);
}
