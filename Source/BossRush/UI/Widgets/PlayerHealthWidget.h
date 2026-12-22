// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PlayerHealthWidget.generated.h"

class UProgressBar;
class UTextBlock;

/*
로컬 플레이어 체력 위젯 베이스 클래스. (WBP_PlayerHealth의 부모)
체력바, 현재/최대 체력 숫자, 피격 시 지연 후 줄어드는 트레일 바를 가진다.
UMainHUDWidget이 BindWidget으로 포함하고, 값은 UpdateHealth로만 받는다. Tick 폴링은 하지 않는다.
*/
UCLASS(Abstract)
class BOSSRUSH_API UPlayerHealthWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "HUD|Health")
    void UpdateHealth(float InCurrent, float InMax);

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UProgressBar> HealthBar;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UProgressBar> HealthTrailBar;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> CurrentHealthText;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> MaxHealthText;

    // 피격 후 트레일이 줄어들기 시작할 때까지 기다리는 시간(초)
    UPROPERTY(EditDefaultsOnly, Category = "HUD|Health")
    float HealthTrailDelay = 0.5f;

    // 트레일이 줄어드는 속도(초당 비율)
    UPROPERTY(EditDefaultsOnly, Category = "HUD|Health")
    float HealthTrailDrainSpeed = 0.5f;

    // 트레일 갱신 타이머 간격(초)
    UPROPERTY(EditDefaultsOnly, Category = "HUD|Health")
    float HealthTrailUpdateInterval = 0.016f;

private:
    void StartHealthTrailDrain();
    void StepHealthTrail();
    void StopHealthTrail();
    void SetHealthTrailPercent(float InPercent);

    float HealthPercent = 1.0f;
    float HealthTrailPercent = 1.0f;

    FTimerHandle HealthTrailDelayTimerHandle;
    FTimerHandle HealthTrailStepTimerHandle;
};
