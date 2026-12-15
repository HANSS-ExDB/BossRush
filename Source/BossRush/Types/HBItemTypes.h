#pragma once

#include "CoreMinimal.h"
#include "HBItemTypes.generated.h"


/** 아이템의 종류를 구분하는 열거형 */
UENUM(BlueprintType)
enum class EHBItemType : uint8
{
	Weapon,        // 무기
	Mod,           // 장착형 능력치 변경 모듈
	BossMaterial,  // 보스 처치 시 획득하는 고유 소재
	Material,      // 일반 제작 및 강화 소재
	Consumable     // 회복제 등의 소모품
};

/** 아이템의 희귀도를 구분하는 열거형 */
UENUM(BlueprintType)
enum class EHBItemRarity : uint8
{
	Common,        // 일반
	Uncommon,      // 고급
	Rare,          // 희귀
	Epic,          // 영웅
	Legendary      // 전설
};

/** 능력치 종류. 최종 능력치 계산은 Loot 파트의 능력치 컴포넌트 한 곳에서만 한다. */
UENUM(BlueprintType)
enum class EHBStat : uint8    //열거형
{
	Damage,					// 공격력
	FireRate,				// 연사 속도
	ReloadSpeed,			// 재장전 속도
	MagazineSize,			// 탄창 용량
	MaxHP,					// 최대 체력
	MoveSpeed				// 이동 속도
};

/** 능력치 수정 방식. 합산을 먼저 하고 곱산을 나중에 한다. */
UENUM(BlueprintType)
enum class EHBModifierOp : uint8 //열거형
{
	Add,
	Multiply
};

/** 보유 아이템 한 묶음. 이름·아이콘은 저장하지 않고 ItemId로 아이템 정의 에셋에서 읽는다. */
USTRUCT(BlueprintType)
struct BOSSRUSH_API FHBItemStack    //구조체
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	FName ItemId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item", meta = (ClampMin = "0"))  //CLampMin = 변수를 편집할때 입력 할 수 있는 최솟값을 제한 하는 데이터
	int32 Count = 0;

	/** 무기·모드처럼 하나씩 구분해야 하는 아이템의 고유 ID. 재료는 비워 둔다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	FGuid InstanceId;
};

/** 능력치 수정치 하나 (모드, 강화 보너스) */
USTRUCT(BlueprintType)
struct BOSSRUSH_API FHBStatModifier     //구조체
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stat")
	EHBStat Stat = EHBStat::Damage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stat")
	EHBModifierOp Op = EHBModifierOp::Add;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stat")
	float Value = 0.0f;
};

/** 장착 장비. 무기·모드는 FHBItemStack::InstanceId로 가리킨다. 세부 구성은 Loot 파트가 확정한다. */
USTRUCT(BlueprintType)
struct BOSSRUSH_API FHBLoadout      //구조체
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loadout")
	FGuid PrimaryWeaponId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loadout")
	FGuid SecondaryWeaponId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loadout")
	TArray<FGuid> EquippedModIds;
};
