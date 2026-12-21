#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "HBGameRulesDataAsset.generated.h"

class UDataTable;

/** 인원·다운·소생 규칙 (DA_GameRules, 개발용 DA_GameRules_Dev). AHBGameMode가 읽는다. */
UCLASS(BlueprintType)
class BOSSRUSH_API UHBGameRulesDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** 출격 인원 (고정) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Players", meta = (ClampMin = "1"))
	int32 RequiredPlayers = 4;

	/** 출격에 필요한 최소 인원. 개발용 에셋에서는 1 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Players", meta = (ClampMin = "1"))
	int32 MinPlayersToStart = 4;

	/** 전원 준비 후 출격까지 (초) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ready", meta = (ClampMin = "0.0"))
	float ReadyCountdown = 5.0f;

	/** 다운 후 사망까지 (초) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Down", meta = (ClampMin = "0.0"))
	float BleedOutDuration = 30.0f;

	/** 소생 홀드 (초) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Down", meta = (ClampMin = "0.0"))
	float ReviveDuration = 4.0f;

	/** 소생 시 체력 비율 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Down", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ReviveHealthRatio = 0.3f;

	/** 보스전당 다운 허용 횟수 (초안). 넘으면 바로 사망 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Down", meta = (ClampMin = "0"))
	int32 MaxDownsPerBoss = 2;

	/** 상호작용 거리 (cm). 서버는 1.2배까지 허용 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Interact", meta = (ClampMin = "0.0"))
	float MaxInteractDistance = 300.0f;

	/** 부위 배율 표 (DT_HitZoneMultiplier, 행 구조 FHBHitZoneMultiplierRow, 행 이름 = EHBHitZone 이름). 비어 있으면 배율 1 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage", meta = (RequiredAssetDataTags = "RowStructure=/Script/BossRush.HBHitZoneMultiplierRow"))
	TObjectPtr<UDataTable> HitZoneMultiplierTable;
};
