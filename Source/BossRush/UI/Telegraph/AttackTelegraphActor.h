// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UI/Telegraph/AttackTelegraphTypes.h"
#include "AttackTelegraphActor.generated.h"

class UDecalComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;

/*
보스 공격 범위를 바닥에 미리 보여주는 표시 액터. (BP_AttackTelegraph의 부모)
AHUDManager가 각 클라이언트에서 로컬로 스폰하며 복제하지 않는다. 판정·피해는 하지 않는다.
범위 안쪽이 예고 시간 동안 차오르고, 다 차면 짧게 사라진 뒤 스스로 파괴된다.
*/
UCLASS()
class BOSSRUSH_API AAttackTelegraphActor : public AActor
{
    GENERATED_BODY()

public:
    AAttackTelegraphActor();

    // 표시 시작. 스폰 직후 한 번 부른다. 인자는 AHUDManager::ShowAttackTelegraph와 같다
    void StartTelegraph(const FAttackTelegraphSpec& InSpec, const FVector& InOrigin, float InYaw, double InHitServerTime = 0.0);

protected:
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Telegraph")
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Telegraph")
    TObjectPtr<UDecalComponent> TelegraphDecal;

    // M_AttackTelegraph 또는 그 인스턴스. 색·테두리 굵기·투명도는 머티리얼에서 조절
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Telegraph")
    TObjectPtr<UMaterialInterface> TelegraphMaterial;

    // 데칼이 닿는 높이의 절반 (cm). 크면 경사에도 그려지지만 캐릭터 다리에도 묻는다
    UPROPERTY(EditDefaultsOnly, Category = "Telegraph")
    float ProjectionHalfHeight = 40.0f;

    // 바닥을 찾을 때 시작 지점에서 아래로 내려가는 최대 거리 (cm)
    UPROPERTY(EditDefaultsOnly, Category = "Telegraph")
    float FloorTraceDistance = 1000.0f;

    // 다 찬 뒤 사라지는 시간 (초)
    UPROPERTY(EditDefaultsOnly, Category = "Telegraph")
    float FadeOutDuration = 0.15f;

    // 갱신 주기 (초). Tick 대신 이 간격의 반복 타이머를 쓴다
    UPROPERTY(EditDefaultsOnly, Category = "Telegraph")
    float UpdateInterval = 0.016f;

private:
    FVector FindFloorLocation(const FVector& InOrigin) const;
    void ApplyShape(const FAttackTelegraphSpec& InSpec, const FVector& InOrigin, float InYaw);
    void StepTelegraph();

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> TelegraphMID;

    // 예고 전체 시간과 다 차는 시각 (이 클라이언트의 월드 시간, 초)
    double TelegraphDuration = 0.0;
    double LocalHitTime = 0.0;

    FTimerHandle StepTimerHandle;
};
