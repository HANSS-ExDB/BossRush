#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Types/HBCombatTypes.h"
#include "HBWeaponDataAsset.generated.h"

// 헤더에서는 포인터 타입만 사용하므로 클래스의 전체 정의 대신 이름만 미리 선언한다.
class UAnimMontage;

// 무기 Skeletal Mesh 포인터에 사용할 클래스 이름을 미리 선언한다.
class USkeletalMesh;

// 사격음과 재장전 사운드 포인터에 사용할 클래스 이름을 미리 선언한다.
class USoundBase;


UCLASS(BlueprintType)
class BOSSRUSH_API UHBWeaponDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Identity")
	// 무기를 식별하는 키이며, 기본값은 Weapon_AR다.
	FName WeaponId = FName(TEXT("Weapon_AR"));

	// 부위별 배율을 적용하기 전의 무기 기본 피해량이다.
	// 발사할 때 FHBDamageInfo의 BaseDamage에 전달한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Damage", meta = (ClampMin = "0.0"))
	// AR의 기준 피해량은 25다.
	float BaseDamage = 25.0f;

	// 이 무기가 사용하는 피해 종류를 에디터에서 설정한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Damage")
	// 기본값은 총알 피해인 Ballistic이다.
	EHBDamageType DamageType = EHBDamageType::Ballistic;

	// 연사 속도를 에디터에서 분당 발사 수(RPM) 단위로 설정한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Fire", meta = (ClampMin = "1.0"))
	// 600 RPM은 초당 10발, 발사 간격 0.1초에 해당한다.
	float FireRate = 600.0f;

	// 발사 버튼을 누르고 있는 동안 계속 발사하는지 설정한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Fire")
	// true면 연사(AR, SMG), false면 누를 때마다 한 발(샷건, 권총)이다.
	bool bIsAutomatic = true;

	// 한 번 발사할 때 나가는 탄환 또는 산탄 펠릿 수를 설정한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Fire", meta = (ClampMin = "1"))
	// AR은 한 번 발사할 때 탄환 하나를 발사한다.
	int32 PelletsPerShot = 1;

	// 탄창에 들어가는 최대 탄약 수를 설정한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Ammo", meta = (ClampMin = "1"))
	// AR 탄창에는 30발이 들어간다.
	int32 MagazineSize = 30;

	// 출격 시작 시 지급할 예비 탄약 수를 설정한다.
	// 실제 플레이 중 줄어드는 탄약 수는 무기 컴포넌트가 관리한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Ammo", meta = (ClampMin = "0"))
	// AR은 시작 시 예비 탄약 240발을 가진다.
	int32 ReserveAmmo = 240;

	// 재장전에 걸리는 시간을 초 단위로 설정한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Ammo", meta = (ClampMin = "0.0"))
	// AR 재장전 시간은 2.2초다.
	float ReloadTime = 2.2f;

	// 유효 사거리를 센티미터 단위로 설정한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Fire", meta = (ClampMin = "0.0"))
	// 5000cm는 50m다.
	float EffectiveRange = 5000.0f;

	// 발사할 때 위쪽으로 적용할 반동 크기를 설정한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Recoil")
	// 기준 수직 반동은 1.2다.
	float VerticalRecoil = 1.2f;

	// 발사할 때 좌우 방향으로 적용할 반동의 최대 범위를 설정한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Recoil")
	// 예를 들어 ±0.6 범위에서 수평 반동을 정할 수 있다.
	float HorizontalRecoilRange = 0.6f;

	// 사격을 멈춘 뒤 반동이 원래 조준 위치로 돌아오는 속도를 설정한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Recoil")
	// 기준 반동 회복 속도는 8이다.
	float RecoilRecoverySpeed = 8.0f;

	// 기본 탄퍼짐 각도를 도 단위로 설정한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Spread")
	// 정지 상태·비조준 시 기본 탄퍼짐은 1.5도다.
	float BaseSpreadAngle = 1.5f;

	// 이동 중 기본 탄퍼짐에 곱할 배율을 설정한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Spread")
	// 이동 중 탄퍼짐은 기본값의 1.8배가 된다.
	float MovingSpreadMultiplier = 1.8f;

	// 조준 중 기본 탄퍼짐에 곱할 배율을 설정한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Spread")
	// 조준 중 탄퍼짐은 기본값의 0.3배가 된다.
	float ADSSpreadMultiplier = 0.3f;

	// 무기의 외형으로 사용할 스켈레탈 메시를 에디터에서 지정한다. 총의 노리쇠나 탄창 같은 부품을 따로 움직이거나 무기 자체 애니메이션을 재생하려면 USkeletalMesh를 써야합니다
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Mesh")
	// 아직 메시를 지정하지 않았으므로 nullptr로 초기화한다.
	TObjectPtr<USkeletalMesh> WeaponMesh = nullptr;

	// 무기 메시에서 총구 위치를 찾을 소켓 이름을 설정한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Mesh")
	// 메시의 기본 총구 소켓 이름은 Muzzle이다.
	FName MuzzleSocketName = FName(TEXT("Muzzle"));

	// 사격 애니메이션에 사용할 몽타주를 에디터에서 지정한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Animation")
	// 아직 몽타주를 지정하지 않았으므로 nullptr로 초기화한다.
	TObjectPtr<UAnimMontage> FireMontage = nullptr;

	// 재장전 애니메이션에 사용할 몽타주를 에디터에서 지정한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Animation")
	// 아직 몽타주를 지정하지 않았으므로 nullptr로 초기화한다.
	TObjectPtr<UAnimMontage> ReloadMontage = nullptr;

	// 사격할 때 재생할 사운드를 에디터에서 지정한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Audio")
	// 아직 사운드를 지정하지 않았으므로 nullptr로 초기화한다.
	TObjectPtr<USoundBase> FireSound = nullptr;

	// 재장전할 때 재생할 사운드를 에디터에서 지정한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Audio")
	// 아직 사운드를 지정하지 않았으므로 nullptr로 초기화한다.
	TObjectPtr<USoundBase> ReloadSound = nullptr;

	// 클래스 정의를 여기서 끝낸다.
};
