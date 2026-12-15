// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "BossHealthBarWidget.generated.h"

class UProgressBar;
class UTextBlock;
class UWidget;

/*
보스 체력바 위젯 베이스 클래스. (WBP_BossHealthBar의 부모)
보스 이름, 체력바(+감소 흔적 트레일), 페이즈 표시, 약점 노출 표시를 가진다.
보스가 없을 때는 숨겨 두고, HUDManager가 보스 체력에 바인딩할 때 ShowBar로 켠다.
값 갱신은 Set/Update 함수로만 하고, Tick 폴링은 하지 않는다.
*/
UCLASS(Abstract)
class BOSSRUSH_API UBossHealthBarWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // 보스 이름을 넣고 바를 표시. 페이즈·약점 표시는 초기 상태로 되돌린다
    UFUNCTION(BlueprintCallable, Category = "HUD|Boss")
    void ShowBar(const FText& InBossName);

    // 바를 숨기고 트레일 타이머를 멈춘다
    UFUNCTION(BlueprintCallable, Category = "HUD|Boss")
    void HideBar();

    // 체력바와 숫자 갱신. 감소하면 트레일이 지연 후 따라 줄어든다
    UFUNCTION(BlueprintCallable, Category = "HUD|Boss")
    void UpdateHealth(float InCurrent, float InMax);

    // 바인딩 직후처럼 트레일 연출 없이 즉시 값을 맞춘다
    UFUNCTION(BlueprintCallable, Category = "HUD|Boss")
    void SetHealthImmediate(float InCurrent, float InMax);

    // 현재 페이즈 표시 (1부터). 0 이하면 페이즈 표시를 숨긴다
    UFUNCTION(BlueprintCallable, Category = "HUD|Boss")
    void SetPhase(int32 InPhaseNumber);

    // 약점 노출 표시 on/off
    UFUNCTION(BlueprintCallable, Category = "HUD|Boss")
    void SetWeakPointExposed(bool bInExposed);

    UFUNCTION(BlueprintPure, Category = "HUD|Boss")
    bool IsBarShown() const
    {
        return bBarShown;
    }

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> BossNameText;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UProgressBar> BossHealthBar;

    // 체력 감소 흔적 (없어도 동작)
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UProgressBar> BossHealthTrailBar;

    // "75%" 같은 체력 비율 문구 (없어도 동작)
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> BossHealthText;

    // "PHASE 2" 같은 페이즈 문구 (없어도 동작)
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> PhaseText;

    // 약점 노출 중에만 보이는 표시 (아이콘·문구 묶음, 없어도 동작)
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UWidget> WeakPointIndicator;

    // ---- 디자이너 조절값 ----
    UPROPERTY(EditDefaultsOnly, Category = "HUD|Boss")
    FLinearColor HealthNormalColor = FLinearColor(0.85f, 0.1f, 0.1f);

    // 약점 노출 중 체력바 색
    UPROPERTY(EditDefaultsOnly, Category = "HUD|Boss")
    FLinearColor HealthWeakPointColor = FLinearColor(1.0f, 0.4f, 0.0f);

    // 페이즈 문구 형식. {0}에 페이즈 번호가 들어간다
    UPROPERTY(EditDefaultsOnly, Category = "HUD|Boss")
    FText PhaseFormat = NSLOCTEXT("BossHUD", "PhaseFormat", "PHASE {0}");

    // 피격 후 트레일이 줄어들기 시작할 때까지 대기 시간 (초)
    UPROPERTY(EditDefaultsOnly, Category = "HUD|Boss")
    float HealthTrailDelay = 0.6f;

    // 트레일이 줄어드는 속도 (초당 비율, 1.0 = 1초에 바 전체 길이)
    UPROPERTY(EditDefaultsOnly, Category = "HUD|Boss")
    float HealthTrailDrainSpeed = 0.3f;

    // 트레일 갱신 주기 (초). Tick 대신 이 간격의 반복 타이머로 보간
    UPROPERTY(EditDefaultsOnly, Category = "HUD|Boss")
    float HealthTrailUpdateInterval = 0.016f;

private:
    void ApplyHealth(float InCurrent, float InMax);
    void StartHealthTrailDrain();
    void StepHealthTrail();
    void StopHealthTrail();
    void SetHealthTrailPercent(float InPercent);
    void RefreshBarColor();

    // 현재 체력 비율 (0~1)
    float HealthPercent = 1.0f;

    // 트레일 바 비율 (0~1). 항상 HealthPercent 이상
    float HealthTrailPercent = 1.0f;

    bool bBarShown = false;
    bool bWeakPointExposed = false;

    FTimerHandle HealthTrailDelayTimerHandle;
    FTimerHandle HealthTrailStepTimerHandle;
};
