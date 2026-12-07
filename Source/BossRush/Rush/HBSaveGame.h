#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Types/HBItemTypes.h"
#include "HBSaveGame.generated.h"

/** 플레이어별 저장 (각자 PC). 저장·불러오기 흐름은 v0.2에서 만든다. */
UCLASS()
class BOSSRUSH_API UHBSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	/** 보유 아이템 (재료, 무기, 모드) */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save")
	TArray<FHBItemStack> Items;

	/** 무기 ID별 강화 레벨 */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save")
	TMap<FName, int32> WeaponLevels;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save")
	int32 CharacterLevel = 1;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save")
	FHBLoadout Loadout;

	/** 보상을 이미 저장한 러시 (중복 방지) */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save")
	TArray<FGuid> ClaimedRushIds;
};
