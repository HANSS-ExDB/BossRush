#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Types/HBItemTypes.h"
#include "HBItemDefinition.generated.h"

class UTexture2D;

/**
 * 아이템의 공통 원본 데이터를 관리하는 클래스
 *
 * 하나의 아이템 정의를 여러 플레이어가 공유한다.
 * 보유 수량, 현재 강화 단계 등의 개별 정보는
 * 이 클래스가 아닌 별도의 인벤토리 데이터에서 관리한다.
 */
UCLASS(BlueprintType)
class BOSSRUSH_API UHBItemDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:

	// ==========================================
	// 아이템 기본 정보
	// ==========================================

	// 아이템 종류를 식별하기 위한 고유 이름
	// 예시: Weapon_Vanguard, Mod_Overclock
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FName ItemId = NAME_None;

	// UI에 표시할 아이템 이름
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FText ItemName;

	// UI에 표시할 아이템 설명
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FText Description;

	// 무기, 모드, 소재, 소모품 등의 아이템 종류
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	EHBItemType ItemType = EHBItemType::Material;

	// 아이템의 희귀도 및 등급
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	EHBItemRarity Rarity = EHBItemRarity::Common;

	// 아이템 아이콘
	// UI에서 필요한 시점에 별도로 로딩할 수 있도록
	// 소프트 레퍼런스를 사용한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	TSoftObjectPtr<UTexture2D> Icon;


	// ==========================================
	// 인벤토리 정보
	// ==========================================

	// 하나의 인벤토리 슬롯에 중첩할 수 있는 최대 수량
	// 1이면 중첩 불가능
	// 2 이상이면 중첩 가능
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory",
		meta = (ClampMin = "1"))
	int32 MaxStack = 1;


	// ==========================================
	// 능력치 정보
	// ==========================================

	// 아이템 장착 시 적용되는 능력치 수정치 목록
	// 하나의 아이템이 여러 능력치를 변경할 수 있다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stat")
	TArray<FHBStatModifier> StatModifiers;


	// ==========================================
	// 강화 정보
	// ==========================================

	// 해당 아이템의 최대 강화 가능 단계
	// 0이면 강화 불가능
	// 1 이상이면 강화 가능
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Upgrade",
		meta = (ClampMin = "0"))
	int32 MaxUpgradeLevel = 0;
};
