// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Widgets/AmmoWidget.h"
#include "Components/TextBlock.h"

void UAmmoWidget::NativeConstruct()
{
    Super::NativeConstruct();

    // 시작 상태: 무기 아이콘은 보이고 재장전 표시는 숨김
    SetReloading(false);
}

void UAmmoWidget::UpdateAmmo(int32 InCurrent, int32 InReserve)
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

void UAmmoWidget::SetReloading(bool bInReloading)
{
    // 재장전 중에는 무기 아이콘 대신 재장전 표시를 보여 준다
    if (WeaponIcon)
    {
        WeaponIcon->SetVisibility(bInReloading ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
    }

    if (ReloadIndicator)
    {
        ReloadIndicator->SetVisibility(bInReloading ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    }
}
