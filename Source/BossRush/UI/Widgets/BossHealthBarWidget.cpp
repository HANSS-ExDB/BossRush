// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Widgets/BossHealthBarWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "TimerManager.h"

void UBossHealthBarWidget::NativeConstruct()
{
    Super::NativeConstruct();

    // 시작 상태: 보스가 바인딩되기 전까지 숨김
    HideBar();
}

void UBossHealthBarWidget::NativeDestruct()
{
    StopHealthTrail();

    Super::NativeDestruct();
}

void UBossHealthBarWidget::ShowBar(const FText& InBossName)
{
    if (BossNameText)
    {
        BossNameText->SetText(InBossName);
    }

    SetPhase(0);
    SetWeakPointExposed(false);

    bBarShown = true;
    SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UBossHealthBarWidget::HideBar()
{
    StopHealthTrail();

    bBarShown = false;
    SetVisibility(ESlateVisibility::Collapsed);
}

void UBossHealthBarWidget::UpdateHealth(float InCurrent, float InMax)
{
    const float PreviousPercent = HealthPercent;
    ApplyHealth(InCurrent, InMax);

    if (HealthPercent < PreviousPercent)
    {
        // 피격: 트레일은 이전 값에 머물다가 지연 후 줄어들기 시작 (연속 피격 시 지연 재시작)
        StopHealthTrail();
        if (UWorld* World = GetWorld())
        {
            World->GetTimerManager().SetTimer(HealthTrailDelayTimerHandle, this, &UBossHealthBarWidget::StartHealthTrailDrain, HealthTrailDelay, false);
        }
    }
    else if (HealthTrailPercent < HealthPercent)
    {
        // 회복: 트레일을 즉시 현재 체력에 맞춤
        StopHealthTrail();
        SetHealthTrailPercent(HealthPercent);
    }
}

void UBossHealthBarWidget::SetHealthImmediate(float InCurrent, float InMax)
{
    StopHealthTrail();
    ApplyHealth(InCurrent, InMax);
    SetHealthTrailPercent(HealthPercent);
}

void UBossHealthBarWidget::ApplyHealth(float InCurrent, float InMax)
{
    const float SafeMax = FMath::Max(InMax, 1.0f);
    const float Clamped = FMath::Clamp(InCurrent, 0.0f, SafeMax);

    HealthPercent = Clamped / SafeMax;

    if (BossHealthBar)
    {
        BossHealthBar->SetPercent(HealthPercent);
    }

    if (BossHealthText)
    {
        // 체력이 남아 있으면 0%로 보이지 않게 올림
        const int32 Percent = FMath::CeilToInt(HealthPercent * 100.0f);
        BossHealthText->SetText(FText::Format(NSLOCTEXT("BossHUD", "HealthPercent", "{0}%"), FText::AsNumber(Percent)));
    }
}

void UBossHealthBarWidget::SetPhase(int32 InPhaseNumber)
{
    if (!PhaseText)
    {
        return;
    }

    if (InPhaseNumber <= 0)
    {
        PhaseText->SetVisibility(ESlateVisibility::Collapsed);
        return;
    }

    PhaseText->SetText(FText::Format(PhaseFormat, FText::AsNumber(InPhaseNumber)));
    PhaseText->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UBossHealthBarWidget::SetWeakPointExposed(bool bInExposed)
{
    bWeakPointExposed = bInExposed;

    if (WeakPointIndicator)
    {
        WeakPointIndicator->SetVisibility(bWeakPointExposed ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    }

    RefreshBarColor();
}

void UBossHealthBarWidget::RefreshBarColor()
{
    if (BossHealthBar)
    {
        BossHealthBar->SetFillColorAndOpacity(bWeakPointExposed ? HealthWeakPointColor : HealthNormalColor);
    }
}

void UBossHealthBarWidget::StartHealthTrailDrain()
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().SetTimer(HealthTrailStepTimerHandle, this, &UBossHealthBarWidget::StepHealthTrail, HealthTrailUpdateInterval, true);
    }
}

void UBossHealthBarWidget::StepHealthTrail()
{
    const float NewTrail = FMath::FInterpConstantTo(HealthTrailPercent, HealthPercent, HealthTrailUpdateInterval, HealthTrailDrainSpeed);
    SetHealthTrailPercent(NewTrail);

    if (FMath::IsNearlyEqual(HealthTrailPercent, HealthPercent))
    {
        StopHealthTrail();
    }
}

void UBossHealthBarWidget::StopHealthTrail()
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(HealthTrailDelayTimerHandle);
        World->GetTimerManager().ClearTimer(HealthTrailStepTimerHandle);
    }
}

void UBossHealthBarWidget::SetHealthTrailPercent(float InPercent)
{
    HealthTrailPercent = InPercent;

    if (BossHealthTrailBar)
    {
        BossHealthTrailBar->SetPercent(HealthTrailPercent);
    }
}
