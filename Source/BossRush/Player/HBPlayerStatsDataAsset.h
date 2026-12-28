// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "HBPlayerStatsDataAsset.generated.h"

/**
 * 플레이어 기동과 카메라 값 (DA_Player_Default).
 * 다운, 소생 규칙은 UHBGameRulesDataAsset에서 관리.
 */
UCLASS(BlueprintType)
class BOSSRUSH_API UHBPlayerStatsDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	// 기본 최대 체력. 추후에 캐릭터 레벨 보너스는 능력치에서 더한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "1.0"))
	float MaxHP = 100.0f;

	// 걷기 속도 (cm/s)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "1.0"))
	float WalkSpeed = 450.0f;

	// 달리기 속도, (cm/s)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "1.0"))
	float SprintSpeed = 650.0f;

	// 조준 중 이동속도 배율
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "0.1", ClampMax = "1.0"))
	float ADSSpeedMultiplier = 0.6f;

	// 다운 상태 이동 속도, (cm/s)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "0.0"))
	float DownedCrawlSpeed = 120.0f;

	// 조준X Spring Arm 길이
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "0.0"))
	float HipArmLength = 300.0f;

	// 조준O Spring Arm 길이
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "0.0"))
	float ADSArmLength = 120.0f;

	// 조준X 오른쪽 어깨 오프셋 (x, y, z)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera")
	FVector HipSocketOffset = FVector(0.0f, 60.0f, 20.0f);

	// 조준O 오른쪽 어깨 오프셋 (x, y, z)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera")
	FVector ADSSocketOffset = FVector(0.0f, 45.0f, 15.0f);

	// 조준X Field of View
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "5.0", ClampMax = "170.0"))
	float HipFOV = 90.0f;

	// 조준O Field of View
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "5.0", ClampMax = "170.0"))
	float ADSFOV = 65.0f;

	// 조준X <-> 조준O 전환 보간 속도
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "0.0"))
	float CameraInterpSpeed = 12.0f;

	// 화면 중앙 조준점(Crosshair) 계산 거리 (cm) -> 총알 사거리
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aim", meta = (ClampMin = "0.0"))
	float CrosshairTraceDistance = 10000.0f;

	// 사격 키를 뗀 뒤 몸이 카메라 방향을 계속 보는 시간 (초)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aim", meta = (ClampMin = "0.0"))
	float FireStanceHoldTime = 0.5f;
};
