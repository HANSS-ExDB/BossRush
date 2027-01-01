// HBWeaponComponent.cpp

#include "Combat/HBWeaponComponent.h"

#include "CollisionQueryParams.h"
#include "Combat/HBWeaponActor.h"      // AHBWeaponActor
#include "Combat/HBWeaponDataAsset.h"  // UHBWeaponDataAsset
#include "Components/SkeletalMeshComponent.h"
#include "Core/HBCharacterBase.h"      // 상태 태그(HasStateTag)
#include "DrawDebugHelpers.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/HBAimProvider.h"  // AddRecoil
#include "Interfaces/HBDamageable.h"   // UHBDamageable, IHBDamageable
#include "Loot/HBStatComponent.h"      // GetFinalStat(ReloadSpeed)
#include "Net/UnrealNetwork.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "TimerManager.h"
#include "Types/HBCombatTypes.h"       // FHBDamageInfo, EHBHitZone, EHBDamageType, HBCollision
#include "Types/HBGameplayTags.h"      // State.Player.Reloading, Downed, Aiming

DEFINE_LOG_CATEGORY_STATIC(LogHBWeapon, Log, All);

// 무기 컴포넌트에서만 쓰는 설정값과 보조 함수를 모아 둔거다
namespace HBWeaponComponentPrivate
{
	// 약점 판정에 쓰는 피지컬 머티리얼 에셋 이름
	const FName WeakPointPhysicalMaterialName(TEXT("PM_WeakPoint"));

	// 총구와 조준점이 이 거리(cm) 이하이면 "겹쳤다"(밀착 사격)고 본다.
	constexpr float MuzzleOverlapTolerance = 5.0f;

	// 밀착 사격일 때 총구에서 카메라 방향으로 확인하는 트레이스 길이(cm).
	constexpr float PointBlankTraceDistance = 15.0f;

	
	// 이 속도(cm/s)보다 빠르면 이동 중으로 보고 탄퍼짐을 늘린다.
	constexpr float MovingSpeedThreshold = 10.0f;

	// 재장전 중 취소와 완료를 확인하는 간격(초).
	constexpr float ReloadCheckInterval = 0.1f;

	
	// 피격 결과로 피격 부위를 판정한다. 우선순위: WeakPoint > Head > Limb > Body.
	//대소문자를 구분하지 않는다.
	EHBHitZone ResolveHitZone(const FHitResult& InHit)
	{
		// 1) 약점: 맞은 표면의 피지컬 머티리얼 이름이 PM_WeakPoint인 경우
		const UPhysicalMaterial* PhysMaterial = InHit.PhysMaterial.Get();

		// PhysMaterial이 nullptr이 아니고, 이름이 PM_WeakPoint이면 약점으로 판정
		if (PhysMaterial != nullptr && PhysMaterial->GetFName() == WeakPointPhysicalMaterialName)
		{
			return EHBHitZone::WeakPoint;
		}

		// 2) 머리, 3) 팔·손·다리·발, 4) 그 외이면 Body로 판정한다. (실제 스켈레톤의 본 이름에 맞춰 조정한다)
		if (InHit.BoneName.IsNone())
		{
			return EHBHitZone::Body;
		}

		const FString BoneString = InHit.BoneName.ToString();

		// 2) 머리
		if (BoneString.Contains(TEXT("head"), ESearchCase::IgnoreCase))
		{
			return EHBHitZone::Head;
		}

		// 3) 팔·손·다리·발. 실제 스켈레톤의 본 이름에 맞춰 조정한다.
		static const TCHAR* const LimbKeywords[] =
		{
			TEXT("arm"),
			TEXT("hand"),
			TEXT("leg"),
			TEXT("thigh"),
			TEXT("calf"),
			TEXT("foot")
		};

		for (const TCHAR* LimbKeyword : LimbKeywords)
		{
			if (BoneString.Contains(LimbKeyword, ESearchCase::IgnoreCase))
			{
				return EHBHitZone::Limb;
			}
		}

		// 4) 그 외
		return EHBHitZone::Body;
	}
}

UHBWeaponComponent::UHBWeaponComponent()
{
	// 사격은 입력 시에만 실행하므로 Tick을 사용하지 않는다.
	PrimaryComponentTick.bCanEverTick = false;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	// Server RPC와 EquippedWeapon 복제를 위해 컴포넌트 복제를 켠다.
	SetIsReplicatedByDefault(true);
}

void UHBWeaponComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// 서버의 어떤 변수를 클라이언트에 복제할지 등록하는 언리얼 매크로다.
	DOREPLIFETIME(UHBWeaponComponent, EquippedWeapon);
}

void UHBWeaponComponent::SetEquippedWeapon(AHBWeaponActor* InWeaponActor)
{
	const AActor* Owner = GetOwner();

	// 서버 권한이 없고 Owner가 유효하지 않으면 장착 상태를 바꾸지 않는다.
	if (!IsValid(Owner) || !Owner->HasAuthority())
	{
		// 장착 상태는 서버만 바꾼다. 클라이언트 값은 복제로 받는다.
		UE_LOG(LogHBWeapon, Warning, TEXT("SetEquippedWeapon: Must be called on the server."));
		return;
	}

	// 무기를 바꾸면 이전 무기의 연사와 재장전을 멈춘다.
	StopAutomaticFire();
	StopReload();

	// 이전 무기는 숨긴다. 숨김 상태는 클라이언트로 복제된다.
	if (IsValid(EquippedWeapon) && EquippedWeapon != InWeaponActor)
	{
		EquippedWeapon->SetActorHiddenInGame(true);
	}

	// 서버에서 장착 무기를 바꾼다. 클라이언트는 복제로 받는다.
	EquippedWeapon = InWeaponActor;

	if (IsValid(EquippedWeapon))
	{
		EquippedWeapon->SetActorHiddenInGame(false);
		AttachEquippedWeapon();
	}

	ObserveEquippedWeaponAmmo();
}

void UHBWeaponComponent::OnRep_EquippedWeapon()
{
	ObserveEquippedWeaponAmmo();
}

void UHBWeaponComponent::ObserveEquippedWeaponAmmo()
{
	if (AHBWeaponActor* PreviousWeapon = ObservedWeapon.Get())
	{
		PreviousWeapon->OnAmmoChanged.RemoveAll(this);
	}

	ObservedWeapon = EquippedWeapon;

	if (IsValid(EquippedWeapon))
	{
		EquippedWeapon->OnAmmoChanged.AddUObject(this, &UHBWeaponComponent::HandleWeaponAmmoChanged);
	}

	// 무기를 바꾼 순간의 탄약도 알린다.
	HandleWeaponAmmoChanged();
}

void UHBWeaponComponent::HandleWeaponAmmoChanged()
{
	const bool bHasWeapon = IsValid(EquippedWeapon);
	OnAmmoChanged.Broadcast(
		bHasWeapon ? EquippedWeapon->GetCurrentAmmo() : 0,
		bHasWeapon ? EquippedWeapon->GetReserveAmmo() : 0);
}

void UHBWeaponComponent::AttachEquippedWeapon()
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	USkeletalMeshComponent* CharacterMesh = Character ? Character->GetMesh() : nullptr;

	// 소켓이 없는데 붙이면 무기가 메시 원점(발밑)에 붙으므로 경고만 남기고 붙이지 않는다.
	if (!IsValid(CharacterMesh) || !CharacterMesh->DoesSocketExist(WeaponSocketName))
	{
		UE_LOG(LogHBWeapon, Warning, TEXT("AttachEquippedWeapon: Socket '%s' was not found on %s."), *WeaponSocketName.ToString(), *GetNameSafe(GetOwner()));
		return;
	}

	EquippedWeapon->AttachToComponent(CharacterMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, WeaponSocketName);
	UE_LOG(LogHBWeapon, Verbose, TEXT("AttachEquippedWeapon: %s attached to '%s' on %s."), *EquippedWeapon->GetName(), *WeaponSocketName.ToString(), *Character->GetName());
}

AHBWeaponActor* UHBWeaponComponent::GetEquippedWeapon() const
{
	return EquippedWeapon;
}

void UHBWeaponComponent::RequestFireSingleShot()
{
	// 서버에서 호출하면 RPC가 로컬에서 바로 실행되고,
	// 소유 클라이언트에서 호출하면 서버로 전송된다.
	ServerFireSingleShot();
}

void UHBWeaponComponent::StartFire()
{
	ServerStartFire();
}

void UHBWeaponComponent::StopFire()
{
	ServerStopFire();
}

void UHBWeaponComponent::Reload()
{
	ServerReload();
}

void UHBWeaponComponent::ServerReload_Implementation()
{
	AHBCharacterBase* Character = Cast<AHBCharacterBase>(GetOwner());
	const UHBWeaponDataAsset* WeaponData = IsValid(EquippedWeapon) ? EquippedWeapon->WeaponDataAsset.Get() : nullptr;
	UWorld* World = GetWorld();
	if (!IsValid(Character) || !IsValid(WeaponData) || World == nullptr)
	{
		return;
	}

	if (IsReloading() || IsOwnerDowned() || !EquippedWeapon->CanReload())
	{
		return;
	}

	StopAutomaticFire();

	// 재장전 시간 = 무기의 ReloadTime ÷ 최종 ReloadSpeed. 예: 2.2초 ÷ 1.1 = 2초
	const float BaseReloadTime = FMath::IsFinite(WeaponData->ReloadTime) ? FMath::Max(WeaponData->ReloadTime, 0.0f) : 0.0f;
	const float ReloadSpeed = GetFinalReloadSpeed();
	const float ReloadTime = BaseReloadTime / ReloadSpeed;
	ReloadEndTime = World->GetTimeSeconds() + ReloadTime;

	Character->SetStateTag(HBGameplayTags::State_Player_Reloading, true);
	World->GetTimerManager().SetTimer(
		ReloadTimerHandle,
		this,
		&UHBWeaponComponent::UpdateReload,
		HBWeaponComponentPrivate::ReloadCheckInterval,
		true);

	UE_LOG(LogHBWeapon, Verbose, TEXT("Reload: %s started (%.2f s, ReloadSpeed %.2f)."), *EquippedWeapon->GetName(), ReloadTime, ReloadSpeed);
}

float UHBWeaponComponent::GetFinalReloadSpeed() const
{
	const AActor* Owner = GetOwner();
	const UHBStatComponent* StatComponent = Owner ? Owner->FindComponentByClass<UHBStatComponent>() : nullptr;
	if (StatComponent == nullptr)
	{
		return 1.0f;
	}

	const float ReloadSpeed = StatComponent->GetFinalStat(EHBStat::ReloadSpeed);
	if (!FMath::IsFinite(ReloadSpeed) || ReloadSpeed <= UE_KINDA_SMALL_NUMBER)
	{
		UE_LOG(LogHBWeapon, Warning, TEXT("GetFinalReloadSpeed: Invalid ReloadSpeed %.2f on %s. Using 1.0."), ReloadSpeed, *Owner->GetName());
		return 1.0f;
	}

	return ReloadSpeed;
}

void UHBWeaponComponent::UpdateReload()
{
	if (IsOwnerDowned() || !IsValid(EquippedWeapon))
	{
		StopReload();
		UE_LOG(LogHBWeapon, Verbose, TEXT("Reload: canceled."));
		return;
	}

	if (GetWorld()->GetTimeSeconds() < ReloadEndTime)
	{
		return;
	}

	StopReload();
	EquippedWeapon->RefillMagazine();
	UE_LOG(LogHBWeapon, Verbose, TEXT("Reload: finished. Ammo %d / %d."), EquippedWeapon->GetCurrentAmmo(), EquippedWeapon->GetReserveAmmo());
}

void UHBWeaponComponent::StopReload()
{
	UWorld* World = GetWorld();
	if (World == nullptr || !World->GetTimerManager().IsTimerActive(ReloadTimerHandle))
	{
		return;
	}

	World->GetTimerManager().ClearTimer(ReloadTimerHandle);

	if (AHBCharacterBase* Character = Cast<AHBCharacterBase>(GetOwner()))
	{
		Character->SetStateTag(HBGameplayTags::State_Player_Reloading, false);
	}
}

bool UHBWeaponComponent::IsReloading() const
{
	const AHBCharacterBase* Character = Cast<AHBCharacterBase>(GetOwner());
	return Character && Character->HasStateTag(HBGameplayTags::State_Player_Reloading);
}

bool UHBWeaponComponent::IsOwnerDowned() const
{
	const AHBCharacterBase* Character = Cast<AHBCharacterBase>(GetOwner());
	return Character && Character->HasStateTag(HBGameplayTags::State_Player_Downed);
}

void UHBWeaponComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopAutomaticFire();

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ReloadTimerHandle);
	}

	Super::EndPlay(EndPlayReason);
}

void UHBWeaponComponent::ServerFireSingleShot_Implementation()
{
	PerformServerSingleShot();
}

void UHBWeaponComponent::ServerStartFire_Implementation()
{
	StopAutomaticFire();

	// 누른 순간 바로 한 발을 쏘고, 연사 무기면 이어서 예약한다.
	PerformServerSingleShot();
	ScheduleNextAutomaticShot();
}

void UHBWeaponComponent::ServerStopFire_Implementation()
{
	StopAutomaticFire();
}

void UHBWeaponComponent::SendRecoil(const UHBWeaponDataAsset& WeaponData)
{
	const float Pitch = WeaponData.VerticalRecoil;
	const float HorizontalRange = FMath::Abs(WeaponData.HorizontalRecoilRange);
	const float Yaw = FMath::FRandRange(-HorizontalRange, HorizontalRange);

	ClientApplyRecoil(Pitch, Yaw, WeaponData.RecoilRecoverySpeed);
}

void UHBWeaponComponent::ClientApplyRecoil_Implementation(float Pitch, float Yaw, float RecoverySpeed)
{
	// 반동은 직접 조종하는 플레이어의 화면에서만 처리한다.
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (!OwnerPawn || !OwnerPawn->IsLocallyControlled())
	{
		return;
	}

	UE_LOG(LogHBWeapon, Verbose, TEXT("Recoil: Pitch %.2f, Yaw %.2f, RecoverySpeed %.1f"), Pitch, Yaw, RecoverySpeed);

	// 시점을 올리고 되돌리는 것은 Player가 처리한다. 한 발에 한 번만 불러야 한다.
	if (IHBAimProvider* AimProvider = Cast<IHBAimProvider>(GetOwner()))
	{
		AimProvider->AddRecoil(Pitch, Yaw, RecoverySpeed);
	}
}

void UHBWeaponComponent::ScheduleNextAutomaticShot()
{
	// 다운되거나 재장전 중이거나 탄창이 비면 연사를 끝낸다. 다시 쏘려면 발사 버튼을 다시 눌러야 한다.
	if (IsOwnerDowned() || IsReloading() || (IsValid(EquippedWeapon) && EquippedWeapon->GetCurrentAmmo() <= 0))
	{
		return;
	}

	const UHBWeaponDataAsset* WeaponData = IsValid(EquippedWeapon) ? EquippedWeapon->WeaponDataAsset.Get() : nullptr;
	UWorld* World = GetWorld();
	if (!IsValid(WeaponData) || World == nullptr || !WeaponData->bIsAutomatic)
	{
		return;
	}

	const float FireRate = WeaponData->FireRate;
	if (!FMath::IsFinite(FireRate) || FireRate <= 0.0f)
	{
		return;
	}

	// 보통은 다음 발사가 허용되는 시간까지 기다린다. 이번 발사가 실패해 그 시간이 갱신되지 않았으면 한 간격 뒤에 다시 시도한다.
	const double RemainingTime = NextAllowedFireTime - World->GetTimeSeconds();
	const double Delay = RemainingTime > 0.0 ? RemainingTime : 60.0 / static_cast<double>(FireRate);

	// SetTimer는 0 이하의 시간을 받으면 타이머를 해제하므로 최솟값을 둔다.
	World->GetTimerManager().SetTimer(
		AutomaticFireTimerHandle,
		this,
		&UHBWeaponComponent::HandleAutomaticFire,
		FMath::Max(static_cast<float>(Delay), UE_KINDA_SMALL_NUMBER),
		false);
}

void UHBWeaponComponent::HandleAutomaticFire()
{
	// 조종하는 플레이어가 없으면 버튼을 뗐다는 요청이 오지 않으므로 여기서 멈춘다.
	if (!IsValid(GetOwnerController()))
	{
		return;
	}

	PerformServerSingleShot();
	ScheduleNextAutomaticShot();
}

void UHBWeaponComponent::MulticastWeaponFired_Implementation()
{
	OnWeaponFired.Broadcast();
}

void UHBWeaponComponent::StopAutomaticFire()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AutomaticFireTimerHandle);
	}
}

void UHBWeaponComponent::PerformServerSingleShot()
{
	using namespace HBWeaponComponentPrivate;

	// ---- 1. 서버 권한과 기본 데이터 확인 ----
	AActor* Owner = GetOwner();
	if (!IsValid(Owner) || !Owner->HasAuthority())
	{
		return;
	}

	if (IsOwnerDowned())
	{
		UE_LOG(LogHBWeapon, Verbose, TEXT("PerformServerSingleShot: %s is downed."), *Owner->GetName());
		return;
	}

	if (!IsValid(EquippedWeapon))
	{
		UE_LOG(LogHBWeapon, Verbose, TEXT("PerformServerSingleShot: No equipped weapon on %s."), *Owner->GetName());
		return;
	}

	if (IsReloading() || EquippedWeapon->GetCurrentAmmo() <= 0)
	{
		UE_LOG(LogHBWeapon, Verbose, TEXT("PerformServerSingleShot: %s is reloading or out of ammo."), *EquippedWeapon->GetName());
		return;
	}

	const UHBWeaponDataAsset* WeaponData = EquippedWeapon->WeaponDataAsset;
	if (!IsValid(WeaponData))
	{
		UE_LOG(LogHBWeapon, Warning, TEXT("PerformServerSingleShot: %s has no WeaponDataAsset."), *EquippedWeapon->GetName());
		return;
	}

	const float EffectiveRange = WeaponData->EffectiveRange;
	if (!FMath::IsFinite(EffectiveRange) || EffectiveRange <= 0.0f)
	{
		UE_LOG(LogHBWeapon, Warning, TEXT("PerformServerSingleShot: EffectiveRange must be a finite positive value in %s."), *WeaponData->GetName());
		return;
	}

	const float BaseDamage = WeaponData->BaseDamage;
	if (!FMath::IsFinite(BaseDamage) || BaseDamage < 0.0f)
	{
		UE_LOG(LogHBWeapon, Warning, TEXT("PerformServerSingleShot: Invalid BaseDamage in %s."), *WeaponData->GetName());
		return;
	}

	const float FireRate = WeaponData->FireRate; // 분당 발사 수(RPM)
	if (!FMath::IsFinite(FireRate) || FireRate <= 0.0f)
	{
		UE_LOG(LogHBWeapon, Warning, TEXT("PerformServerSingleShot: FireRate must be a finite positive RPM value in %s."), *WeaponData->GetName());
		return;
	}

	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}

	// ---- 2. 서버 측 최소 발사 간격 검사 ----
	// 클라이언트가 RPC를 빠르게 반복 호출해도 FireRate보다 빨리 쏘지 못하게 한다.
	const double CurrentTime = World->GetTimeSeconds();
	if (CurrentTime < NextAllowedFireTime)
	{
		UE_LOG(LogHBWeapon, Verbose, TEXT("PerformServerSingleShot: Fire request rejected by fire interval on %s."), *Owner->GetName());
		return;
	}

	const double FireInterval = 60.0 / static_cast<double>(FireRate); // RPM → 발사 간격(초)

	// ---- 3. 서버가 알고 있는 시점으로 화면 중앙 방향을 구한다 ----
	FVector ViewLocation;
	FRotator ViewRotation;
	if (!TryGetAimViewPoint(ViewLocation, ViewRotation))
	{
		return;
	}

	// 여기까지 통과하면 실제로 한 발을 쏜 것으로 보고 발사 간격을 시작한다. 빗맞거나 막혀도 적용된다.
	// 연사 타이머는 프레임 단위로 실행되어 조금씩 늦는다. 한 프레임 이내로 늦었으면 원래 예정 시간을 기준으로 삼아 연사 속도가 느려지지 않게 한다.
	const bool bFiredOnSchedule = CurrentTime - NextAllowedFireTime <= World->GetDeltaSeconds();
	NextAllowedFireTime = (bFiredOnSchedule ? NextAllowedFireTime : CurrentTime) + FireInterval;

	// 빗맞거나 총구가 막혀도 한 발을 쓴다.
	EquippedWeapon->ConsumeAmmo();

	// 발사가 확정됐으므로 모든 머신에 알린다. 사격 애니메이션은 이 알림을 받아 재생한다.
	MulticastWeaponFired();

	// 반동은 쏜 플레이어에게만 보낸다. 사격 애니메이션과 맞추기 위해 빗나가거나 총구가 막혀도 준다.
	SendRecoil(*WeaponData);

	// ViewRotation.Vector()는 회전값을 단위 벡터로 변환한다. (방향만 나타내고 크기는 1)
	const FVector ViewDirection = ViewRotation.Vector();

	FCollisionQueryParams TraceParams;
	BuildWeaponTraceParams(TraceParams);

	// ---- 4. 1차 조준 트레이스: 카메라 → 화면 중앙 방향 10000cm ----
	// 이 결과는 조준점(어디를 겨누는지)을 찾는 데만 쓰고, 피해 대상 확정에는 쓰지 않는다.
	const FVector AimTraceEnd = ViewLocation + ViewDirection * AimTraceDistance;

	FHitResult AimHit;
	// 카메라에서 화면 중앙 방향으로 1차 트레이스를 쏴서 조준점을 찾는다.
	const bool bAimHit = World->LineTraceSingleByChannel(AimHit, ViewLocation, AimTraceEnd, HBCollision::WeaponTrace, TraceParams);
	// 조준점은 맞은 지점이 있으면 그 지점, 없으면 화면 중앙 방향 끝점이다.
	const FVector AimPoint = bAimHit ? FVector(AimHit.ImpactPoint) : AimTraceEnd;

	// ---- 5. 총구 위치와 총구 경로 안전성 확인 (모든 사격 공통) ----
	const FVector MuzzleLocation = EquippedWeapon->GetMuzzleTransform().GetLocation();
	if (MuzzleLocation.ContainsNaN())
	{
		return;
	}

	// 캐릭터 중심에서 총구까지 막혀 있으면 총구가 벽 안이나 벽 너머에 있는 것이다.
	// 이 상태에서 총구 트레이스를 하면 벽 너머를 맞힐 수 있으므로, 분기와 관계없이 피해 없이 종료한다.
	if (!IsMuzzlePathClear(MuzzleLocation, TraceParams))
	{
		UE_LOG(LogHBWeapon, Verbose, TEXT("PerformServerSingleShot: Muzzle path is blocked. Shot blocked."));

// 디버그 라인 표시
#if ENABLE_DRAW_DEBUG
		if (bDrawDebugTraces)
		{
			// 파란선: 카메라 조준 트레이스, 자홍점: 막힌 총구
			DrawDebugLine(World, ViewLocation, AimPoint, FColor::Blue, false, DebugDrawDuration, 0, 0.5f);
			// 자홍점: 캐릭터 위치에서 총구까지
			DrawDebugLine(World, Owner->GetActorLocation(), MuzzleLocation, FColor::Magenta, false, DebugDrawDuration, 0, 1.0f);
			// 자홍점: 막힌 총구
			DrawDebugPoint(World, MuzzleLocation, 12.0f, FColor::Magenta, false, DebugDrawDuration);
		}
#endif

		return;
	}

	// ---- 6. 총구에서 쏠 방향과 거리를 정한다 ----
	const FVector MuzzleToAim = AimPoint - MuzzleLocation; // 총구에서 조준점까지의 벡터
	const float DistanceToAim = MuzzleToAim.Size();        // 총구에서 조준점까지의 거리

	FVector ShotDirection = ViewDirection;
	float ShotTraceLength = EffectiveRange;
	if (DistanceToAim <= MuzzleOverlapTolerance)
	{
		// 밀착 사격: 총구와 조준점이 거의 겹쳐 방향을 구할 수 없으므로, 카메라 방향으로 짧게 쏜다.
		// 총구가 대상 콜리전 안쪽에서 시작하면 맞히지 못한다. 피해를 주지 않는 쪽으로 안전하게 실패한다.
		ShotTraceLength = FMath::Min(PointBlankTraceDistance, EffectiveRange);
	}
	else
	{
		ShotDirection = MuzzleToAim / DistanceToAim;

		// 조준점이 총구 뒤쪽이면 총구가 이미 조준한 표면을 지나 파고든 상황이다.
		// 다른 방향으로 대신 쏘면 벽 너머를 맞힐 수 있으므로 발사가 막힌 것으로 처리한다.
		if (FVector::DotProduct(ShotDirection, ViewDirection) <= 0.0f)
		{
			UE_LOG(LogHBWeapon, Verbose, TEXT("PerformServerSingleShot: Aim point is behind the muzzle. Shot blocked."));
#if ENABLE_DRAW_DEBUG
			if (bDrawDebugTraces)
			{
				// 파란선: 카메라 조준 트레이스, 자홍점: 막힌 총구
				DrawDebugLine(World, ViewLocation, AimPoint, FColor::Blue, false, DebugDrawDuration, 0, 0.5f);
				DrawDebugPoint(World, MuzzleLocation, 12.0f, FColor::Magenta, false, DebugDrawDuration);
			}
#endif
			return;
		}
	}

#if ENABLE_DRAW_DEBUG
	if (bDrawDebugTraces)
	{
		// 파란선: 카메라 조준 트레이스
		DrawDebugLine(World, ViewLocation, AimPoint, FColor::Blue, false, DebugDrawDuration, 0, 0.5f);
	}
#endif

	// ---- 7. 펠릿을 탄퍼짐 안에서 무작위 방향으로 쏜다. 샷건이 아니면 펠릿은 1개다 ----
	const int32 PelletCount = FMath::Max(WeaponData->PelletsPerShot, 1);
	const float SpreadAngle = GetCurrentSpreadAngle();
	const float SpreadRadians = FMath::DegreesToRadians(SpreadAngle);

	int32 HitCount = 0;
	for (int32 PelletIndex = 0; PelletIndex < PelletCount; ++PelletIndex)
	{
		// VRandCone은 ShotDirection에서 최대 SpreadRadians만큼 벗어난 방향을 고른다.
		const FVector PelletDirection = FMath::VRandCone(ShotDirection, SpreadRadians);
		if (FirePellet(*WeaponData, MuzzleLocation, PelletDirection, ShotTraceLength, TraceParams))
		{
			++HitCount;
		}
	}

	UE_LOG(LogHBWeapon, Verbose, TEXT("Shot: %s, Pellets %d, Spread %.2f deg, Damaged %d."),
		*WeaponData->WeaponId.ToString(), PelletCount, SpreadAngle, HitCount);
}

bool UHBWeaponComponent::FirePellet(const UHBWeaponDataAsset& WeaponData, const FVector& MuzzleLocation, const FVector& Direction, float TraceLength, const FCollisionQueryParams& TraceParams)
{
	using namespace HBWeaponComponentPrivate;

	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return false;
	}

	const FVector TraceEnd = MuzzleLocation + Direction * TraceLength;
	FHitResult Hit;
	const bool bHit = World->LineTraceSingleByChannel(Hit, MuzzleLocation, TraceEnd, HBCollision::WeaponTrace, TraceParams);

#if ENABLE_DRAW_DEBUG
	if (bDrawDebugTraces)
	{
		// 빨간선: 총구 사격 트레이스, 노란점: 실제 피격 지점
		DrawDebugLine(World, MuzzleLocation, bHit ? FVector(Hit.ImpactPoint) : TraceEnd, FColor::Red, false, DebugDrawDuration, 0, 1.0f);
		if (bHit)
		{
			DrawDebugPoint(World, Hit.ImpactPoint, 12.0f, FColor::Yellow, false, DebugDrawDuration);
		}
	}
#endif

	if (!bHit)
	{
		return false; // 빗맞음
	}

	AActor* HitActor = Hit.GetActor();
	if (!IsValid(HitActor))
	{
		return false;
	}

	IHBDamageable* Damageable = Cast<IHBDamageable>(HitActor);
	if (Damageable == nullptr)
	{
		return false; // 벽, 바닥 등 피해를 받지 않는 대상
	}

	// BaseDamage는 펠릿 하나의 피해다. 부위 배율은 받는 쪽에서 곱하므로 여기서 곱하지 않는다.
	FHBDamageInfo DamageInfo;
	DamageInfo.BaseDamage = WeaponData.BaseDamage;
	DamageInfo.HitZone = ResolveHitZone(Hit);
	DamageInfo.DamageType = WeaponData.DamageType;
	DamageInfo.DamageCauser = EquippedWeapon;               // 직접 피해 원인은 무기 액터
	DamageInfo.InstigatorController = GetOwnerController(); // 피해를 일으킨 플레이어의 컨트롤러

	Damageable->ApplyDamage(DamageInfo);
	return true;
}

float UHBWeaponComponent::GetCurrentSpreadAngle() const
{
	const UHBWeaponDataAsset* WeaponData = IsValid(EquippedWeapon) ? EquippedWeapon->WeaponDataAsset.Get() : nullptr;
	const AActor* Owner = GetOwner();
	if (!IsValid(WeaponData) || !IsValid(Owner))
	{
		return 0.0f;
	}

	float SpreadAngle = WeaponData->BaseSpreadAngle;
	if (Owner->GetVelocity().Size() > HBWeaponComponentPrivate::MovingSpeedThreshold)
	{
		SpreadAngle *= WeaponData->MovingSpreadMultiplier;
	}

	const AHBCharacterBase* Character = Cast<AHBCharacterBase>(Owner);
	if (Character && Character->HasStateTag(HBGameplayTags::State_Player_Aiming))
	{
		SpreadAngle *= WeaponData->ADSSpreadMultiplier;
	}

	return FMath::Clamp(SpreadAngle, 0.0f, 45.0f);
}

bool UHBWeaponComponent::TryGetAimViewPoint(FVector& OutViewLocation, FRotator& OutViewRotation) const
{
	OutViewLocation = FVector::ZeroVector;   // 초기화
	OutViewRotation = FRotator::ZeroRotator; // 초기화

	const AController* Controller = GetOwnerController();
	if (!IsValid(Controller))
	{
		UE_LOG(LogHBWeapon, Verbose, TEXT("TryGetAimViewPoint: Owner has no controller."));
		return false;
	}

	// 서버가 알고 있는 컨트롤러 시점을 가져온다.
	// 원격 클라이언트의 경우 이 값이 클라이언트 화면의 실제 카메라 위치와 같다고 단정할 수 없다.
	// 특히 숄더 카메라의 붐 충돌로 카메라가 당겨지는 상황은 2인 리슨 서버에서 반드시 확인한다.
	// 차이가 크면, 클라이언트가 시점을 보내고 서버가 Pawn 위치 기준으로 검증하는 방식으로 바꾼다.
	Controller->GetPlayerViewPoint(OutViewLocation, OutViewRotation);

	if (OutViewLocation.ContainsNaN() || OutViewRotation.ContainsNaN())
	{
		return false;
	}

	return true;
}

bool UHBWeaponComponent::IsMuzzlePathClear(const FVector& InMuzzleLocation, const FCollisionQueryParams& InParams) const
{
	const AActor* Owner = GetOwner();
	UWorld* World = GetWorld();
	if (!IsValid(Owner) || World == nullptr)
	{
		return false;
	}

	// Owner 위치(캐릭터 중심)에서 총구까지 막는 것이 있으면 총구가 벽 안이나 벽 너머에 있는 것이다.
	// Owner와 장착 무기는 InParams에서 이미 무시하므로 자기 몸과 총은 막는 것으로 보지 않는다.
	FHitResult PathHit;
	const bool bBlocked = World->LineTraceSingleByChannel(
		PathHit,
		Owner->GetActorLocation(),
		InMuzzleLocation,
		HBCollision::WeaponTrace,
		InParams);

	return !bBlocked; // 막히지 않았으면 총구 경로가 안전하다.
}

void UHBWeaponComponent::BuildWeaponTraceParams(FCollisionQueryParams& OutParams) const
{
	//- FCollisionQueryParams(...) : 트레이스 설정 객체를 생성한다.
	//- SCENE_QUERY_STAT(HBWeaponTrace) : 이 트레이스를 프로파일러나 디버깅에서 HBWeaponTrace라는 이름으로 구분하게 한다.충돌 채널을 지정하는 건 아니다.
	//- false : 복잡한 메시의 삼각형까지 검사하는 복합 충돌 대신, 보통 단순 충돌 형태(Simple Collision)를 사용하겠다는 뜻이다.
	//- OutParams = : 생성한 설정을 OutParams에 대입한다.
	OutParams = FCollisionQueryParams(SCENE_QUERY_STAT(HBWeaponTrace), false);
	// - bReturnPhysicalMaterial = true : 트레이스 결과에서 피지컬 머티리얼 정보를 반환하도록 설정한다. 약점 판정에 필요하다.
	OutParams.bReturnPhysicalMaterial = true; 

	if (AActor* Owner = GetOwner())
	{
		// Owner를 무시하도록 설정한다. 자기 몸과 총은 막는 것으로 보지 않는다.
		OutParams.AddIgnoredActor(Owner);
	}

	if (IsValid(EquippedWeapon))
	{
		// Owner와 장착 무기를 무시하도록 설정한다. 자기 몸과 총은 막는 것으로 보지 않는다.
		OutParams.AddIgnoredActor(EquippedWeapon);
	}
}

AController* UHBWeaponComponent::GetOwnerController() const
{
	AActor* Owner = GetOwner();
	if (!IsValid(Owner))
	{
		return nullptr;
	}

	if (const APawn* OwnerPawn = Cast<APawn>(Owner))
	{
		if (AController* PawnController = OwnerPawn->GetController())
		{
			return PawnController;
		}
	}

	// Owner가 Pawn이 아니거나 Pawn이지만 컨트롤러가 없으면, Owner의 InstigatorController를 반환한다.
	if (AController* InstigatorController = Owner->GetInstigatorController())
	{
		return InstigatorController;
	}

	return Cast<AController>(Owner);
}
