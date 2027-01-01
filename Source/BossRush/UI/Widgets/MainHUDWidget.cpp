// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Widgets/MainHUDWidget.h"
#include "UI/Widgets/PlayerHealthWidget.h"
#include "UI/Widgets/AmmoWidget.h"
#include "UI/Widgets/CrosshairWidget.h"
#include "UI/Widgets/InteractPromptWidget.h"
#include "Engine/World.h"
#include "TimerManager.h"

void UMainHUDWidget::NativeConstruct()
{
    Super::NativeConstruct();

    // 시작 상태: 피격 표시는 숨김 (크로스헤어·탄약 초기 상태는 각 부품이 정한다)
    HideDamageIndicator();
}

void UMainHUDWidget::NativeDestruct()
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(DamageIndicatorTimerHandle);
    }

    Super::NativeDestruct();
}

void UMainHUDWidget::UpdateHealth(float InCurrent, float InMax)
{
    // 체력 표시는 체력 부품에 넘긴다 (HUDManager·HUDTest는 이 함수를 그대로 쓴다)
    if (PlayerHealthPanel)
    {
        PlayerHealthPanel->UpdateHealth(InCurrent, InMax);
    }
}

void UMainHUDWidget::UpdateAmmo(int32 InCurrent, int32 InReserve)
{
    // 탄약 표시는 탄약 부품에 넘긴다
    if (AmmoPanel)
    {
        AmmoPanel->UpdateAmmo(InCurrent, InReserve);
    }
}

void UMainHUDWidget::SetReloading(bool bInReloading)
{
    if (AmmoPanel)
    {
        AmmoPanel->SetReloading(bInReloading);
    }
}

void UMainHUDWidget::UpdateSpread(float InSpread)
{
    // 크로스헤어 관련 표시는 크로스헤어 부품에 넘긴다
    if (CrosshairPanel)
    {
        CrosshairPanel->UpdateSpread(InSpread);
    }
}

void UMainHUDWidget::SetADS(bool bInADS)
{
    if (CrosshairPanel)
    {
        CrosshairPanel->SetADS(bInADS);
    }
}

void UMainHUDWidget::ShowHitMarker(EHUDHitMarkerType InType)
{
    if (CrosshairPanel)
    {
        CrosshairPanel->ShowHitMarker(InType);
    }
}

void UMainHUDWidget::ShowInteractPrompt(const FText& InKeyText, const FText& InPromptText)
{
    // 상호작용 안내는 안내 문구 부품에 넘긴다
    if (InteractPromptPanel)
    {
        InteractPromptPanel->ShowPrompt(InKeyText, InPromptText);
    }
}

void UMainHUDWidget::HideInteractPrompt()
{
    if (InteractPromptPanel)
    {
        InteractPromptPanel->HidePrompt();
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
