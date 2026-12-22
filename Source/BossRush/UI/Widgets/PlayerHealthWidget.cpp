// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Widgets/PlayerHealthWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "TimerManager.h"

void UPlayerHealthWidget::NativeConstruct()
{
    Super::NativeConstruct();

    SetHealthTrailPercent(HealthPercent);
}

void UPlayerHealthWidget::NativeDestruct()
{
    StopHealthTrail();

    Super::NativeDestruct();
}

void UPlayerHealthWidget::UpdateHealth(float InCurrent, float InMax)
{
    const float SafeMax = FMath::Max(InMax, 1.0f);
    const float Clamped = FMath::Clamp(InCurrent, 0.0f, SafeMax);
    const float NewPercent = Clamped / SafeMax;
    const bool bTookDamage = NewPercent < HealthPercent;

    HealthPercent = NewPercent;

    if (HealthBar)
    {
        HealthBar->SetPercent(HealthPercent);
    }

    if (CurrentHealthText)
    {
        CurrentHealthText->SetText(FText::AsNumber(FMath::CeilToInt(Clamped)));
    }

    if (MaxHealthText)
    {
        MaxHealthText->SetText(FText::AsNumber(FMath::CeilToInt(SafeMax)));
    }

    if (bTookDamage)
    {
        // 피격: 트레일은 이전 값에 머물다가 지연 후 줄어들기 시작 (연속 피격 시 지연 재시작)
        StopHealthTrail();
        if (UWorld* World = GetWorld())
        {
            World->GetTimerManager().SetTimer(HealthTrailDelayTimerHandle, this, &UPlayerHealthWidget::StartHealthTrailDrain, HealthTrailDelay, false);
        }
    }
    else if (HealthTrailPercent < HealthPercent)
    {
        // 회복: 트레일을 즉시 현재 체력에 맞춤
        StopHealthTrail();
        SetHealthTrailPercent(HealthPercent);
    }
}

void UPlayerHealthWidget::StartHealthTrailDrain()
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().SetTimer(HealthTrailStepTimerHandle, this, &UPlayerHealthWidget::StepHealthTrail, HealthTrailUpdateInterval, true);
    }
}

void UPlayerHealthWidget::StepHealthTrail()
{
    const float NewTrail = FMath::FInterpConstantTo(HealthTrailPercent, HealthPercent, HealthTrailUpdateInterval, HealthTrailDrainSpeed);
    SetHealthTrailPercent(NewTrail);

    if (FMath::IsNearlyEqual(HealthTrailPercent, HealthPercent))
    {
        StopHealthTrail();
    }
}

void UPlayerHealthWidget::StopHealthTrail()
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(HealthTrailDelayTimerHandle);
        World->GetTimerManager().ClearTimer(HealthTrailStepTimerHandle);
    }
}

void UPlayerHealthWidget::SetHealthTrailPercent(float InPercent)
{
    HealthTrailPercent = InPercent;

    if (HealthTrailBar)
    {
        HealthTrailBar->SetPercent(HealthTrailPercent);
    }
}
