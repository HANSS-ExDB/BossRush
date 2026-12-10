// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Widgets/MainHUDWidget.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "TimerManager.h"

void UMainHUDWidget::NativeConstruct()
{
    Super::NativeConstruct();

    // 시작 상태: 일시 표시 요소는 숨기고 크로스헤어는 기본 간격으로
    HideHitMarker();
    HideDamageIndicator();
    SetReloading(false);
    SetADS(false);
    UpdateSpread(0.0f);
    SetHealthTrailPercent(HealthPercent);
}

void UMainHUDWidget::NativeDestruct()
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(HitMarkerTimerHandle);
        World->GetTimerManager().ClearTimer(DamageIndicatorTimerHandle);
    }

    StopHealthTrail();

    Super::NativeDestruct();
}

void UMainHUDWidget::UpdateHealth(float InCurrent, float InMax)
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
            World->GetTimerManager().SetTimer(HealthTrailDelayTimerHandle, this, &UMainHUDWidget::StartHealthTrailDrain, HealthTrailDelay, false);
        }
    }
    else if (HealthTrailPercent < HealthPercent)
    {
        // 회복: 트레일을 즉시 현재 체력에 맞춤
        StopHealthTrail();
        SetHealthTrailPercent(HealthPercent);
    }
}

void UMainHUDWidget::StartHealthTrailDrain()
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().SetTimer(HealthTrailStepTimerHandle, this, &UMainHUDWidget::StepHealthTrail, HealthTrailUpdateInterval, true);
    }
}

void UMainHUDWidget::StepHealthTrail()
{
    const float NewTrail = FMath::FInterpConstantTo(HealthTrailPercent, HealthPercent, HealthTrailUpdateInterval, HealthTrailDrainSpeed);
    SetHealthTrailPercent(NewTrail);

    if (FMath::IsNearlyEqual(HealthTrailPercent, HealthPercent))
    {
        StopHealthTrail();
    }
}

void UMainHUDWidget::StopHealthTrail()
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(HealthTrailDelayTimerHandle);
        World->GetTimerManager().ClearTimer(HealthTrailStepTimerHandle);
    }
}

void UMainHUDWidget::SetHealthTrailPercent(float InPercent)
{
    HealthTrailPercent = InPercent;

    if (HealthTrailBar)
    {
        HealthTrailBar->SetPercent(HealthTrailPercent);
    }
}

void UMainHUDWidget::UpdateAmmo(int32 InCurrent, int32 InReserve)
{
    if (AmmoCurrentText)
    {
        AmmoCurrentText->SetText(FText::AsNumber(FMath::Max(InCurrent, 0)));
    }

    if (AmmoReserveText)
    {
        AmmoReserveText->SetText(FText::AsNumber(FMath::Max(InReserve, 0)));
    }
}

void UMainHUDWidget::SetReloading(bool bInReloading)
{
    if (ReloadIndicator)
    {
        ReloadIndicator->SetVisibility(bInReloading ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    }
}

void UMainHUDWidget::UpdateSpread(float InSpread)
{
    const float Offset = CrosshairBaseOffset + FMath::Max(InSpread, 0.0f) * SpreadToPixel;

    if (CrosshairTop)
    {
        CrosshairTop->SetRenderTranslation(FVector2D(0.0f, -Offset));
    }

    if (CrosshairBottom)
    {
        CrosshairBottom->SetRenderTranslation(FVector2D(0.0f, Offset));
    }

    if (CrosshairLeft)
    {
        CrosshairLeft->SetRenderTranslation(FVector2D(-Offset, 0.0f));
    }

    if (CrosshairRight)
    {
        CrosshairRight->SetRenderTranslation(FVector2D(Offset, 0.0f));
    }
}

void UMainHUDWidget::SetADS(bool bInADS)
{
    if (CrosshairRoot)
    {
        CrosshairRoot->SetVisibility(bInADS ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
    }
}

void UMainHUDWidget::ShowHitMarker(EHUDHitMarkerType InType)
{
    if (!HitMarkerImage)
    {
        return;
    }

    FLinearColor Color = HitMarkerNormalColor;
    switch (InType)
    {
    case EHUDHitMarkerType::Headshot:
        Color = HitMarkerHeadshotColor;
        break;
    case EHUDHitMarkerType::Kill:
        Color = HitMarkerKillColor;
        break;
    case EHUDHitMarkerType::WeakPoint:
        Color = HitMarkerWeakPointColor;
        break;
    default:
        break;
    }

    HitMarkerImage->SetColorAndOpacity(Color);
    HitMarkerImage->SetVisibility(ESlateVisibility::HitTestInvisible);

    // 연속 히트 시 타이머를 다시 걸어 표시 시간을 연장
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().SetTimer(HitMarkerTimerHandle, this, &UMainHUDWidget::HideHitMarker, HitMarkerDuration, false);
    }
}

void UMainHUDWidget::ShowDamageIndicator()
{
    if (!DamageIndicator)
    {
        return;
    }

    UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    // 불투명하게 켜고, 반복 타이머로 서서히 투명하게 (연속 피격 시 처음부터 다시)
    DamageIndicator->SetRenderOpacity(1.0f);
    DamageIndicator->SetVisibility(ESlateVisibility::HitTestInvisible);
    DamageIndicatorStartTime = World->GetTimeSeconds();

    World->GetTimerManager().SetTimer(DamageIndicatorTimerHandle, this, &UMainHUDWidget::StepDamageIndicatorFade, DamageIndicatorUpdateInterval, true);
}

void UMainHUDWidget::StepDamageIndicatorFade()
{
    UWorld* World = GetWorld();
    if (!World || !DamageIndicator)
    {
        HideDamageIndicator();
        return;
    }

    // 경과 시간 비율(0~1)을 Alpha로 써서 1 -> 0 Lerp
    const float Elapsed = World->GetTimeSeconds() - DamageIndicatorStartTime;
    const float Alpha = FMath::Clamp(Elapsed / FMath::Max(DamageIndicatorDuration, KINDA_SMALL_NUMBER), 0.0f, 1.0f);

    DamageIndicator->SetRenderOpacity(FMath::Lerp(1.0f, 0.0f, Alpha));

    if (Alpha >= 1.0f)
    {
        HideDamageIndicator();
    }
}

void UMainHUDWidget::HideHitMarker()
{
    if (HitMarkerImage)
    {
        HitMarkerImage->SetVisibility(ESlateVisibility::Collapsed);
    }
}

void UMainHUDWidget::HideDamageIndicator()
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(DamageIndicatorTimerHandle);
    }

    if (DamageIndicator)
    {
        DamageIndicator->SetVisibility(ESlateVisibility::Collapsed);
    }
}

