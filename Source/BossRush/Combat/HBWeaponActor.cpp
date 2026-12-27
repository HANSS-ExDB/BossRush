#include "Combat/HBWeaponActor.h"

#include "Combat/HBWeaponDataAsset.h"
#include "Components/SkeletalMeshComponent.h"
#include "Net/UnrealNetwork.h"

AHBWeaponActor::AHBWeaponActor()
{
	// 이 액터는 매 프레임 실행할 작업이 없다.
	PrimaryActorTick.bCanEverTick = false;

	// 협동 플레이에서 서버가 만든 무기 액터를 복제한다.
	bReplicates = true;

	// 무기 메시를 표시할 컴포넌트를 만든다.
	WeaponMeshComponent =
		CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("WeaponMesh"));

	// 메시 컴포넌트를 액터의 루트로 설정한다.
	SetRootComponent(WeaponMeshComponent);

	// 무기 자체는 현재 충돌 판정에 사용하지 않는다.
	WeaponMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AHBWeaponActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AHBWeaponActor, CurrentAmmo);
	DOREPLIFETIME(AHBWeaponActor, ReserveAmmo);
}

void AHBWeaponActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// DataAsset이 아직 지정되지 않았으면 메시를 비운다.
	if (!WeaponDataAsset || !WeaponDataAsset->WeaponMesh)
	{
		WeaponMeshComponent->SetSkeletalMeshAsset(nullptr);
		return;
	}

	// DataAsset에 지정된 메시를 에디터에서도 미리 보여준다.
	WeaponMeshComponent->SetSkeletalMeshAsset(WeaponDataAsset->WeaponMesh);
}

void AHBWeaponActor::BeginPlay()
{
	Super::BeginPlay();

	// 플레이 시작 시 설정을 적용하고 테스트 로그를 출력한다.
	ApplyWeaponData();

	// 탄약은 서버가 가득 찬 탄창으로 시작시킨다. 클라이언트는 복제로 받는다.
	if (HasAuthority() && WeaponDataAsset)
	{
		CurrentAmmo = WeaponDataAsset->MagazineSize;
		ReserveAmmo = WeaponDataAsset->ReserveAmmo;
		OnAmmoChanged.Broadcast();
	}
}

bool AHBWeaponActor::CanReload() const
{
	return WeaponDataAsset && CurrentAmmo < WeaponDataAsset->MagazineSize && ReserveAmmo > 0;
}

void AHBWeaponActor::ConsumeAmmo()
{
	if (!HasAuthority() || CurrentAmmo <= 0)
	{
		return;
	}

	--CurrentAmmo;
	OnAmmoChanged.Broadcast();
}

void AHBWeaponActor::RefillMagazine()
{
	if (!HasAuthority() || !CanReload())
	{
		return;
	}

	const int32 RefillAmount = FMath::Min(WeaponDataAsset->MagazineSize - CurrentAmmo, ReserveAmmo);
	CurrentAmmo += RefillAmount;
	ReserveAmmo -= RefillAmount;
	OnAmmoChanged.Broadcast();
}

void AHBWeaponActor::OnRep_Ammo()
{
	OnAmmoChanged.Broadcast();
}

void AHBWeaponActor::ApplyWeaponData()
{
	// 데이터 에셋이 지정되지 않았으면 경고를 출력하고 종료한다.
	if (!WeaponDataAsset)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: WeaponDataAsset is not assigned."),
			*GetName());
		return;
	}

	// 런타임에도 데이터 에셋의 메시 설정을 적용한다.
	if (WeaponDataAsset->WeaponMesh)
	{
		WeaponMeshComponent->SetSkeletalMeshAsset(WeaponDataAsset->WeaponMesh);

		// 메시가 있는데 총구 소켓이 없으면 원인을 찾기 쉽도록 경고한다.
		if (!WeaponMeshComponent->DoesSocketExist(WeaponDataAsset->MuzzleSocketName))
		{
			UE_LOG(LogTemp, Warning,
				TEXT("%s: Muzzle socket '%s' was not found."),
				*WeaponDataAsset->WeaponId.ToString(),
				*WeaponDataAsset->MuzzleSocketName.ToString());
		}
	}
	else
	{
		// 아직 메시를 지정하지 않은 상태는 현재 모의 테스트에서 정상이다.
		WeaponMeshComponent->SetSkeletalMeshAsset(nullptr);

		UE_LOG(LogTemp, Log, TEXT("%s: Weapon mesh is not assigned yet."),
			*WeaponDataAsset->WeaponId.ToString());
	}

	// DataAsset에서 읽은 주요 설정값을 출력한다.
	UE_LOG(
		LogTemp,
		Log,
		TEXT("Weapon [%s] loaded: Damage %.1f, FireRate %.1f RPM, Magazine %d, StartReserve %d, Range %.0f cm."),
		*WeaponDataAsset->WeaponId.ToString(),
		WeaponDataAsset->BaseDamage,
		WeaponDataAsset->FireRate,
		WeaponDataAsset->MagazineSize,
		WeaponDataAsset->ReserveAmmo,
		WeaponDataAsset->EffectiveRange
	);
}

FTransform AHBWeaponActor::GetMuzzleTransform() const
{
	// 지정한 총구 소켓이 있으면 소켓의 월드 위치와 회전을 반환한다.
	if (WeaponDataAsset
		&& WeaponMeshComponent
		&& WeaponMeshComponent->DoesSocketExist(WeaponDataAsset->MuzzleSocketName))
	{
		return WeaponMeshComponent->GetSocketTransform(
			WeaponDataAsset->MuzzleSocketName);
	}

	// 메시나 소켓을 아직 지정하지 않았으면 액터의 Transform을 반환한다.
	return GetActorTransform();
}
