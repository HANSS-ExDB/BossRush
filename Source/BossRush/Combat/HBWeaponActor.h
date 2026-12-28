#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HBWeaponActor.generated.h"

class UHBWeaponDataAsset;
class USkeletalMeshComponent;

/** 이 무기의 탄약이 바뀌었을 때 서버와 클라이언트에서 불린다. */
DECLARE_MULTICAST_DELEGATE(FHBOnWeaponAmmoChanged);

UCLASS()
class BOSSRUSH_API AHBWeaponActor : public AActor
{
	GENERATED_BODY()

public:
	AHBWeaponActor();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;
	// 에디터에서 액터를 배치하거나 속성을 변경해 다시 구성할 때 호출된다.
	// 플레이를 시작하기 전에도 무기 메시를 미리 볼 수 있도록 적용한다.
	virtual void OnConstruction(const FTransform& Transform) override;
public:
	// 블루프린트 기본값에서 연결할 무기 설정 데이터
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	TObjectPtr<UHBWeaponDataAsset> WeaponDataAsset = nullptr;

	// 데이터 에셋의 무기 메시를 표시할 컴포넌트
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon")
	TObjectPtr<USkeletalMeshComponent> WeaponMeshComponent = nullptr;

	// 연결된 데이터 에셋 값을 메시 컴포넌트에 적용
	UFUNCTION(BlueprintCallable, Category = "Weapon")
	void ApplyWeaponData();

	// 총구 소켓 위치를 반환. 소켓이 없으면 액터 위치를 반환
	UFUNCTION(BlueprintPure, Category = "Weapon")
	FTransform GetMuzzleTransform() const;

	// 탄창에 남은 탄약
	UFUNCTION(BlueprintPure, Category = "Weapon|Ammo")
	int32 GetCurrentAmmo() const { return CurrentAmmo; }

	// 예비 탄약
	UFUNCTION(BlueprintPure, Category = "Weapon|Ammo")
	int32 GetReserveAmmo() const { return ReserveAmmo; }

	// 탄창이 가득 차지 않았고 예비 탄약이 남아 있으면 true
	bool CanReload() const;

	// 서버 전용. 탄창에서 한 발을 쓴다.
	void ConsumeAmmo();

	// 서버 전용. 탄창의 빈 만큼을 예비 탄약에서 채운다.
	void RefillMagazine();

	FHBOnWeaponAmmoChanged OnAmmoChanged;

private:
	// 탄약은 무기마다 따로 기억한다. 서버에서 바꾸고 클라이언트로 복제한다.
	UPROPERTY(ReplicatedUsing = OnRep_Ammo)
	int32 CurrentAmmo = 0;

	UPROPERTY(ReplicatedUsing = OnRep_Ammo)
	int32 ReserveAmmo = 0;

	UFUNCTION()
	void OnRep_Ammo();
};
