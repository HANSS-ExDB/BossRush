#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "HBDropRow.generated.h"

/**
 * 보스 처치 및 러시 완주 보상에 사용하는 드롭 테이블 구조체
 *
 * DataTable의 한 행에 아이템 하나의 드롭 정보를 저장한다.
 * 서버에서 가중치를 기반으로 아이템을 추첨할 때 사용한다.
 */
USTRUCT(BlueprintType)
struct BOSSRUSH_API FHBDropRow : public FTableRowBase
{
	GENERATED_BODY()

	// ==========================================
	// 아이템 정보
	// ==========================================

	// 지급할 아이템의 고유 식별 ID
	// HBItemDefinition의 ItemId와 동일해야 한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drop")
	FName ItemId = NAME_None;


	// ==========================================
	// 드롭 가중치
	// ==========================================

	// 아이템이 추첨될 상대적인 가중치
	// 전체 가중치 합계에 따라 실제 획득 확률이 결정된다.
	// 0으로 설정하면 추첨 대상에서 제외한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drop",
		meta = (ClampMin = "0"))
	int32 Weight = 1;


	// ==========================================
	// 드롭 수량
	// ==========================================

	// 아이템 당첨 시 최소 지급 수량
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drop",
		meta = (ClampMin = "1"))
	int32 MinCount = 1;

	// 아이템 당첨 시 최대 지급 수량
	// MinCount 이상의 값으로 설정한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drop",
		meta = (ClampMin = "1"))
	int32 MaxCount = 1;
};
