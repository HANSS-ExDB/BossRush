#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "HBBossPatternRow.generated.h"

class UAnimMontage;
class UFXSystemAsset;

/** 공격 방식. 움직임과 판정 모양을 정한다 */
UENUM(BlueprintType)
enum class EHBBossPatternType : uint8
{
	/** 제자리. 원(HitAngle 360) 또는 부채꼴 범위를 한 번 때린다 */
	Area,
	/** 예고한 방향으로 직선 돌진하며 부딪힌 플레이어를 한 번씩 때린다 */
	Charge,
	/** 높이 뛰어오른 뒤 공중에서 무작위로 대상을 정하고, 그 자리로 내려찍어 원 범위를 때린다 */
	Leap
};

/** 공격 세기. 강한 공격은 보스 에셋의 StrongPatternInterval만큼 간격을 두고 나온다 */
UENUM(BlueprintType)
enum class EHBBossPatternGrade : uint8
{
	Weak,
	Strong
};

/**
 * 보스 패턴 한 줄 (DT_BossPattern_01 …). Row Name = 패턴 ID (예: Slam). UHBBossPatternComponent가 고르고 실행한다.
 * 흐름: 예고(TelegraphTime) → 공격 판정 → 후딜(RecoveryTime) → 쿨타임.
 * Area·Leap은 예고가 끝나는 순간이 판정이고, Charge는 예고가 끝나면 달리기 시작한다.
 * Leap만 예고 앞에 준비(LeapWindupTime)와 상승(LeapRiseTime)이 더 있다. 꼭대기에서 대상을 정하면서 예고가 시작된다.
 */
USTRUCT(BlueprintType)
struct BOSSRUSH_API FHBBossPatternRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pattern")
	EHBBossPatternType Type = EHBBossPatternType::Area;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pattern")
	EHBBossPatternGrade Grade = EHBBossPatternGrade::Weak;

	/** 예고 시간 (초). Leap은 공중에서 대상을 정한 순간부터 내려찍을 때까지 (내려오는 LeapFallTime 포함) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pattern", meta = (ClampMin = "0.0"))
	float TelegraphTime = 1.0f;

	/** 판정 뒤 제자리에 멈춰 있는 시간 (초). 플레이어가 반격하는 틈 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pattern", meta = (ClampMin = "0.0"))
	float RecoveryTime = 0.5f;

	/** 맞은 플레이어에게 주는 피해 (부위 배율 적용 전, HitZone Body) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pattern", meta = (ClampMin = "0.0"))
	float Damage = 40.0f;

	/** 맞은 플레이어를 밀어내는 속도 (cm/s). 0이면 밀지 않는다 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pattern", meta = (ClampMin = "0.0"))
	float KnockbackSpeed = 0.0f;

	/** 공격 뒤 같은 패턴을 다시 쓸 수 있을 때까지 (초) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pattern", meta = (ClampMin = "0.0"))
	float Cooldown = 3.0f;

	/** 공격 뒤 약점이 열리는지 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pattern")
	bool bExposesWeakPoint = false;

	/** 판정 반지름 (cm). Charge는 달리는 동안 보스 둘레의 판정 반지름 (예고 길의 폭 = Range × 2) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape", meta = (ClampMin = "0.0"))
	float Range = 300.0f;

	/** Area 전용. 판정 원의 중심을 보스 앞쪽(대상 방향)으로 얼마나 옮길지 (cm). 0이면 보스 발밑 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape", meta = (ClampMin = "0.0"))
	float ForwardOffset = 0.0f;

	/** Area 전용. 부채꼴 전체 각도 (도). 360이면 원 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape", meta = (ClampMin = "1.0", ClampMax = "360.0"))
	float HitAngle = 360.0f;

	/** Area 전용. 때리기 직전에 앞으로 튀어 나가는 거리 (cm). 플레이어나 벽에 닿으면 거기서 멈춘다. 판정 범위는 예고한 자리 그대로다. 0이면 제자리 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "0.0"))
	float LungeDistance = 0.0f;

	/** Area 전용. 튀어 나가는 데 걸리는 시간 (초). 예고 시간의 마지막 부분을 쓴다 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "0.05"))
	float LungeTime = 0.2f;

	/** Charge 전용. 돌진 거리 (cm). 내비메시 끝이나 벽을 만나면 그 앞에서 멈춘다 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "0.0"))
	float ChargeDistance = 1400.0f;

	/** Charge 전용. 돌진 속도 (cm/s) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "1.0"))
	float ChargeSpeed = 1300.0f;

	/** Leap 전용. 뛰기 전에 몸을 웅크리는 시간 (초). 아직 예고 범위는 없다 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "0.0"))
	float LeapWindupTime = 0.35f;

	/** Leap 전용. 꼭대기까지 올라가는 시간 (초). 다 올라가면 대상을 정하고 예고를 시작한다 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "0.05"))
	float LeapRiseTime = 0.4f;

	/** Leap 전용. 꼭대기에서 내려찍는 데 걸리는 시간 (초). 예고 시간의 마지막 부분을 쓰고, 그 앞은 대상 자리 위로 옮겨 가는 시간이다 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "0.05"))
	float LeapFallTime = 0.25f;

	/** Leap 전용. 뛰어오르는 높이 (cm). 점프 애니메이션이 스스로 올라가는 높이는 빼고 적는다. 천장이 있으면 그 아래까지만 오른다 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "1.0"))
	float LeapHeight = 500.0f;

	/** 이 거리(cm, 보스와 대상의 중심 사이)보다 가까우면 고르지 않는다 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Selection", meta = (ClampMin = "0.0"))
	float MinUseDistance = 0.0f;

	/** 이 거리(cm)보다 멀면 고르지 않는다 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Selection", meta = (ClampMin = "0.0"))
	float MaxUseDistance = 300.0f;

	/** 고를 확률의 비중. 쓸 수 있는 패턴끼리 비교한다. 0이면 자동으로 고르지 않는다 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Selection", meta = (ClampMin = "0.0"))
	float SelectionWeight = 1.0f;

	/** 예고 시작 때(Leap은 웅크리기 시작할 때) 모든 화면에서 재생할 몽타주. 비어 있으면 재생 안 함 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentation")
	TObjectPtr<UAnimMontage> Montage = nullptr;

	/** 몽타주에서 실제로 내려치는(Charge는 달리기 시작하는) 순간 (초). 0보다 크면 이 순간이 예고가 끝나는 때와 겹치도록 재생 속도를 맞춘다.
	 * Leap은 웅크리기부터 내려찍기까지의 시간으로 맞추므로, 한 구간의 시간만 바꾸면 몽타주의 구간 길이도 같이 고쳐야 한다 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentation", meta = (ClampMin = "0.0"))
	float MontageHitTime = 0.0f;

	/** 예고 이펙트 (나이아가라 또는 캐스케이드). C++는 스폰하지 않고 BP 이벤트 OnPatternTelegraph에 넘긴다 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentation")
	TObjectPtr<UFXSystemAsset> TelegraphVFX = nullptr;
};
