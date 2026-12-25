// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "AttackTelegraphTypes.generated.h"

// 바닥 예고 모양. 값 순서는 M_AttackTelegraph의 Shape 파라미터와 같아야 한다
UENUM(BlueprintType)
enum class EAttackTelegraphShape : uint8
{
    Circle      UMETA(DisplayName = "Circle"),
    Cone        UMETA(DisplayName = "Cone"),
    Rectangle   UMETA(DisplayName = "Rectangle")
};

/*
공격 예고의 모양과 크기. 패턴마다 미리 정해 두는 값만 담는다. 거리는 cm, 각도는 도, 시간은 초.
이 구조체를 그대로 데이터 테이블 행으로 쓰거나, 다른 행 구조체의 멤버로 넣어 쓸 수 있다.
기준 위치·방향과 판정 시간은 실행 중에 정해지므로 AHUDManager::ShowAttackTelegraph의 인자로 넘긴다.

사용 예:
    if (const FAttackTelegraphSpec* Spec = TelegraphTable->FindRow<FAttackTelegraphSpec>(PatternName, TEXT("AttackTelegraph")))
    {
        HUDManager->ShowAttackTelegraph(*Spec, Boss->GetActorLocation(), Boss->GetActorRotation().Yaw, HitServerTime);
    }
*/
USTRUCT(BlueprintType)
struct BOSSRUSH_API FAttackTelegraphSpec : public FTableRowBase
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Telegraph")
    EAttackTelegraphShape Shape = EAttackTelegraphShape::Circle;

    // 예고 시간
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Telegraph", meta = (ClampMin = "0.0"))
    float Duration = 1.0f;

    // 원의 반지름, 부채꼴의 바깥 반지름
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Telegraph", meta = (ClampMin = "1.0", EditCondition = "Shape != EAttackTelegraphShape::Rectangle", EditConditionHides))
    float Radius = 500.0f;

    // 부채꼴에서 잘라낼 안쪽 반지름. 0이면 꽉 찬 부채꼴
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Telegraph", meta = (ClampMin = "0.0", EditCondition = "Shape == EAttackTelegraphShape::Cone", EditConditionHides))
    float InnerRadius = 200.0f;

    // 부채꼴 중심각 (전체 각도)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Telegraph", meta = (ClampMin = "1.0", ClampMax = "359.0", EditCondition = "Shape == EAttackTelegraphShape::Cone", EditConditionHides))
    float ConeAngle = 90.0f;

    // 사각형 가로 (공격 방향의 좌우 폭)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Telegraph", meta = (ClampMin = "1.0", EditCondition = "Shape == EAttackTelegraphShape::Rectangle", EditConditionHides))
    float RectWidth = 200.0f;

    // 사각형 세로 (시작 지점에서 공격 방향으로 뻗는 길이)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Telegraph", meta = (ClampMin = "1.0", EditCondition = "Shape == EAttackTelegraphShape::Rectangle", EditConditionHides))
    float RectLength = 500.0f;

    // 기준 위치에서 옮기는 거리 (X = 앞, Y = 오른쪽). 기준 방향을 따라 돈다
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Telegraph")
    FVector2D LocalOffset = FVector2D::ZeroVector;

    // 기준 방향에서 더 돌리는 각도 (양수 = 오른쪽)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Telegraph", meta = (EditCondition = "Shape != EAttackTelegraphShape::Circle", EditConditionHides))
    float YawOffset = 0.0f;

    static FAttackTelegraphSpec MakeCircle(float InRadius, float InDuration)
    {
        FAttackTelegraphSpec Spec;
        Spec.Shape = EAttackTelegraphShape::Circle;
        Spec.Radius = InRadius;
        Spec.Duration = InDuration;
        return Spec;
    }

    static FAttackTelegraphSpec MakeCone(float InOuterRadius, float InInnerRadius, float InConeAngle, float InDuration)
    {
        FAttackTelegraphSpec Spec;
        Spec.Shape = EAttackTelegraphShape::Cone;
        Spec.Radius = InOuterRadius;
        Spec.InnerRadius = InInnerRadius;
        Spec.ConeAngle = InConeAngle;
        Spec.Duration = InDuration;
        return Spec;
    }

    static FAttackTelegraphSpec MakeRectangle(float InWidth, float InLength, float InDuration)
    {
        FAttackTelegraphSpec Spec;
        Spec.Shape = EAttackTelegraphShape::Rectangle;
        Spec.RectWidth = InWidth;
        Spec.RectLength = InLength;
        Spec.Duration = InDuration;
        return Spec;
    }
};
