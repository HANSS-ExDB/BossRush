#include "Core/HBTestDamageVolume.h"
#include "Components/BoxComponent.h"
#include "Interfaces/HBDamageable.h"
#include "TimerManager.h"

AHBTestDamageVolume::AHBTestDamageVolume()
{
	PrimaryActorTick.bCanEverTick = false;

	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetBoxExtent(FVector(150.0f, 150.0f, 100.0f));
	Box->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Box->SetGenerateOverlapEvents(true);
	Box->SetHiddenInGame(false);
	Box->ShapeColor = FColor::Red;
	RootComponent = Box;
}

void AHBTestDamageVolume::BeginPlay()
{
	Super::BeginPlay();

	// 피해는 게임 규칙이라 서버에서만 준다. 클라이언트에서는 상자만 보인다.
	if (HasAuthority())
	{
		GetWorldTimerManager().SetTimer(DamageTimer, this, &AHBTestDamageVolume::ApplyDamageToOverlapping, Interval, true);
	}
}

void AHBTestDamageVolume::ApplyDamageToOverlapping()
{
	TArray<AActor*> Overlapping;
	Box->GetOverlappingActors(Overlapping);

	for (AActor* Actor : Overlapping)
	{
		if (IHBDamageable* Damageable = Cast<IHBDamageable>(Actor))
		{
			FHBDamageInfo DamageInfo;
			DamageInfo.BaseDamage = Damage;
			DamageInfo.HitZone = HitZone;
			DamageInfo.DamageCauser = this;
			Damageable->ApplyDamage(DamageInfo);
		}
	}
}
