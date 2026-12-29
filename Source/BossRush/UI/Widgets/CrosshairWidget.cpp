// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Widgets/CrosshairWidget.h"
#include "Components/Image.h"
#include "Engine/World.h"
#include "TimerManager.h"

void UCrosshairWidget::NativeConstruct()
{
    Super::NativeConstruct();

    // 시작 상태: 히트마커는 숨기고 크로스헤어는 기본 간격으로
    HideHitMarker();
    SetADS(false);
    UpdateSpread(0.0f);
}

void UCrosshairWidget::NativeDestruct()
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(HitMarkerTimerHandle);
    }

    Super::NativeDestruct();
}

void UCrosshairWidget::UpdateSpread(float InSpread)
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

void UCrosshairWidget::SetADS(bool bInADS)
{
    if (CrosshairRoot)
    {
        const bool bHide = bInADS && bHideCrosshairOnADS;
        CrosshairRoot->SetVisibility(bHide ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
    }
}

void UCrosshairWidget::ShowHitMarker(EHUDHitMarkerType InType)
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
        World->GetTimerManager().SetTimer(HitMarkerTimerHandle, this, &UCrosshairWidget::HideHitMarker, HitMarkerDuration, false);
    }
}

void UCrosshairWidget::HideHitMarker()
{
    if (HitMarkerImage)
    {
        HitMarkerImage->SetVisibility(ESlateVisibility::Collapsed);
    }
}
