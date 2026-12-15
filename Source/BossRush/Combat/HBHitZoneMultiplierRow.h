#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "HBHitZoneMultiplierRow.generated.h"

USTRUCT(BlueprintType)
struct BOSSRUSH_API FHBHitZoneMultiplierRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage", meta = (ClampMin = "0.0"))
	float DamageMultiplier = 1.0f;
};
