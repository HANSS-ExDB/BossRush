#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Types/HBItemTypes.h"
#include "HBLootFunctionLibrary.generated.h"

class UDataTable;
class AActor;

/**
 * 아이템 드롭 및 보상 추첨에 사용하는 공용 함수 라이브러리
 *
 * 보스 보상, 보상 상자, 러시 완주 보너스 등에서
 * 공통으로 사용할 수 있는 추첨 기능을 제공한다.
 */
UCLASS()
class BOSSRUSH_API UHBLootFunctionLibrary
	: public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:

	// ==========================================
	// 아이템 드롭 추첨
	// ==========================================

	/**
	 * 드롭 테이블을 기반으로 아이템을 추첨한다.
	 *
	 * AuthorityActor : 서버 권한을 확인할 액터
	 * DropTable      : 추첨에 사용할 데이터 테이블
	 * RollCount      : 아이템 추첨 횟수
	 *
	 * 반환값 : 추첨된 아이템 목록
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly,
		Category = "Loot|Drop")
	static TArray<FHBItemStack> RollLoot(
		AActor* AuthorityActor,
		UDataTable* DropTable,
		int32 RollCount = 3
	);
};
