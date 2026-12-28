#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "HBBossDataAsset.generated.h"

class ACharacter;
class AHBBossPart;
class UDataTable;
class UMaterialInterface;

/** 파괴 가능한 약점 부위 하나의 설정 */
USTRUCT(BlueprintType)
struct BOSSRUSH_API FHBBossPartConfig
{
	GENERATED_BODY()

	/** 로그·UI에서 쓰는 키 (예: Core) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part")
	FName PartId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part")
	TSubclassOf<AHBBossPart> PartClass;

	/** 붙일 보스 메시의 본 또는 소켓 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part")
	FName SocketName;

	/** 소켓 기준 위치·회전·크기 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part")
	FTransform RelativeTransform;

	/** 부위 체력. 약점이 열려 있을 때만 줄고, 약점 배율이 적용된다 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part", meta = (ClampMin = "1.0"))
	float MaxHP = 600.0f;

	/** 파괴될 때 보스 체력에 추가로 주는 피해 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part", meta = (ClampMin = "0.0"))
	float BreakBonusDamage = 500.0f;

	/** 파괴될 때 보스가 그로기에 빠지는 시간 (초). 0이면 그로기 없음 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part", meta = (ClampMin = "0.0"))
	float StaggerDuration = 5.0f;
};

/**
 * 보스 설정. 보스 하나에 에셋 하나 (DA_Boss_01, DA_Boss_02 … 최대 5개, 이름은 보스 기획 후 정함).
 */
UCLASS(BlueprintType)
class BOSSRUSH_API UHBBossDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	const FHBBossPartConfig* FindPart(FName PartId) const;

	/** 드롭·UI에서 쓰는 키 (예: Boss_01) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss")
	FName BossId = NAME_None;

	/** 보스 체력바·정비 화면 이름 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss")
	FText DisplayName;

	/** 스폰할 보스 (AHBBossCharacter 하위 블루프린트, 예: BP_Boss_01) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss")
	TSubclassOf<ACharacter> BossClass;

	/** 최대 체력. 스폰할 때 이 값으로 가득 채운다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "1.0"))
	float MaxHP = 5000.0f;

	/** 체력이 이 비율 이하가 되면 페이즈 2로 한 번 바뀐다 (0.5 = 50%). 0이면 페이즈 2 없음 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Phase2HealthRatio = 0.5f;

	/** 이동 속도 (CharacterMovement MaxWalkSpeed, cm/s) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "0.0"))
	float MoveSpeed = 400.0f;

	/** 패턴 표 (Row Struct: HBBossPatternRow, 예: DT_BossPattern_01). Row Name이 패턴 ID */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pattern", meta = (RequiredAssetDataTags = "RowStructure=/Script/BossRush.HBBossPatternRow"))
	TObjectPtr<UDataTable> PatternTable;

	/** 패턴 하나가 끝난 뒤 다음 패턴까지 최소 간격 (초). 이 동안은 대상을 쫓아간다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pattern", meta = (ClampMin = "0.0"))
	float PatternInterval = 1.0f;

	/**
	 * 공격 판정을 예고선보다 안쪽으로 줄이는 거리 (cm). 플레이어의 몸 중심이 이만큼 줄인 범위 안에 있어야 맞는다.
	 * 아슬아슬하게 피했을 때 맞지 않게 하는 여유다. 0이면 예고선과 같다
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pattern", meta = (ClampMin = "0.0"))
	float HitInset = 20.0f;

	/** 강한 공격(Grade Strong) 뒤 다음 강한 공격까지 최소 간격 (초). 그 사이에는 약한 공격만 쓴다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pattern", meta = (ClampMin = "0.0"))
	float StrongPatternInterval = 6.0f;

	/** 바닥 예고 표시 머티리얼 (데칼, 예: M_BossTelegraph). 모양과 차오르는 정도는 UHBBossPatternComponent가 넣는다. 비어 있으면 예고가 보이지 않는다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pattern")
	TObjectPtr<UMaterialInterface> TelegraphMaterial;

	/** 파괴 가능한 약점 부위 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "WeakPoint", meta = (TitleProperty = "PartId"))
	TArray<FHBBossPartConfig> Parts;

	/** bExposesWeakPoint 패턴이 끝난 뒤 약점이 열려 있는 시간 (초) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "WeakPoint", meta = (ClampMin = "0.0"))
	float WeakPointExposeDuration = 4.0f;
};
