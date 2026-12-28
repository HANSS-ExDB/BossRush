#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Types/HBItemTypes.h"
#include "HBItemDefinition.generated.h"

class UTexture2D;
class UHBWeaponDataAsset;

/**
 * 아이템의 공통 원본 데이터를 관리하는 클래스
 *
 * 아이템의 기본 정보는 데이터 에셋에서 관리한다.
 * 보유 수량 및 현재 강화 단계 등의 개별 정보는
 * 인벤토리 및 강화 시스템에서 별도로 관리한다.
 */
UCLASS(BlueprintType)
class BOSSRUSH_API UHBItemDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:

	// ==========================================
	// 아이템 기본 정보
	// ==========================================

	// 아이템 종류를 식별하는 고유 ID
	// 예시: Weapon_AR, Mod_DamageUp_C
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	FName ItemId = NAME_None;

	// UI에 표시할 아이템 이름
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	FText ItemName;

	// 인벤토리 및 툴팁에서 사용할 아이템 설명
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	FText Description;

	// 아이템 종류
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	EHBItemType ItemType = EHBItemType::Material;

	// 아이템 희귀도
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	EHBItemRarity Rarity = EHBItemRarity::Common;

	// UI에서 필요할 때 로딩할 아이템 아이콘
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	TSoftObjectPtr<UTexture2D> Icon;


	// ==========================================
	// 인벤토리 정보
	// ==========================================

	// 인벤토리 슬롯 하나에 보유할 수 있는 최대 수량
	// 무기 및 개별 장착 아이템은 1로 설정한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inventory",
		meta = (ClampMin = "1"))
	int32 MaxStack = 1;


	// ==========================================
	// 무기 데이터 연결
	// ==========================================

	// Combat 파트에서 제작한 무기 데이터 에셋을 참조한다.
	// 무기의 기본 공격력, 연사 속도, 탄창 등의 정보를 사용한다.
	// 아이템 종류가 Weapon인 경우에만 에디터에 표시한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon",
		meta = (EditCondition = "ItemType == EHBItemType::Weapon",
			EditConditionHides))
	TObjectPtr<UHBWeaponDataAsset> WeaponData = nullptr;


	// ==========================================
	// 모드 능력치 정보
	// ==========================================

	// 모드 장착 시 적용되는 능력치 수정치 목록
	// 아이템 종류가 Mod인 경우에만 에디터에 표시한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stat",
		meta = (EditCondition = "ItemType == EHBItemType::Mod",
			EditConditionHides))
	TArray<FHBStatModifier> StatModifiers;
};
