#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HBWeaponActor.generated.h"

class UHBWeaponDataAsset;
class USkeletalMeshComponent;

UCLASS()
class BOSSRUSH_API AHBWeaponActor : public AActor
{
	GENERATED_BODY()

public:
	AHBWeaponActor();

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
};
