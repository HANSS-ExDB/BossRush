// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Widgets/TeamMemberStatusWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"

void UTeamMemberStatusWidget::NativeConstruct()
{
    Super::NativeConstruct();

    RefreshVisuals();
}

void UTeamMemberStatusWidget::SetMemberName(const FText& InName)
{
    if (MemberNameText)
    {
        MemberNameText->SetText(InName);
    }
}

void UTeamMemberStatusWidget::UpdateHealth(float InCurrent, float InMax)
{
    const float SafeMax = FMath::Max(InMax, 1.0f);
    const float Clamped = FMath::Clamp(InCurrent, 0.0f, SafeMax);

    HealthPercent = Clamped / SafeMax;

    if (MemberHealthBar)
    {
        MemberHealthBar->SetPercent(HealthPercent);
    }

    const FText CurrentText = FText::AsNumber(FMath::CeilToInt(Clamped));
    const FText MaxText = FText::AsNumber(FMath::CeilToInt(SafeMax));

    if (MemberMaxHealthText)
    {
        MemberMaxHealthText->SetText(MaxText);
    }

    if (MemberHealthText)
    {
        if (MemberMaxHealthText)
        {
            MemberHealthText->SetText(CurrentText);
        }
        else
        {
            MemberHealthText->SetText(FText::Format(NSLOCTEXT("TeamHUD", "HealthFormat", "{0} / {1}"), CurrentText, MaxText));
        }
    }

    RefreshVisuals();
}

void UTeamMemberStatusWidget::SetMemberState(ETeamMemberHUDState InState)
{
    MemberState = InState;

    RefreshVisuals();
}

void UTeamMemberStatusWidget::UpdateStateProgress(float InProgress)
{
    if (StateProgressBar)
    {
        StateProgressBar->SetPercent(FMath::Clamp(InProgress, 0.0f, 1.0f));
    }
}

void UTeamMemberStatusWidget::RefreshVisuals()
{
    const bool bDowned = MemberState == ETeamMemberHUDState::Downed;
    const bool bReviving = MemberState == ETeamMemberHUDState::BeingRevived;
    const bool bDead = MemberState == ETeamMemberHUDState::Dead;
    const bool bShowStateProgress = bDowned || bReviving;

    FLinearColor BarColor = HealthPercent <= LowHealthThreshold ? HealthLowColor : HealthNormalColor;
    FText Label = FText::GetEmpty();

    if (bDowned)
    {
        BarColor = DownedColor;
        Label = DownedLabel;
    }
    else if (bReviving)
    {
        BarColor = RevivingColor;
        Label = RevivingLabel;
    }
    else if (bDead)
    {
        BarColor = DeadColor;
        Label = DeadLabel;
    }

    if (MemberHealthBar)
    {
        MemberHealthBar->SetFillColorAndOpacity(BarColor);
    }

    if (StateProgressBar)
    {
        StateProgressBar->SetFillColorAndOpacity(BarColor);
        StateProgressBar->SetVisibility(bShowStateProgress ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    }

    if (DownedIndicator)
    {
        DownedIndicator->SetVisibility(bShowStateProgress ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    }

    if (DeadIndicator)
    {
        DeadIndicator->SetVisibility(bDead ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    }

    if (StateText)
    {
        StateText->SetText(Label);
        StateText->SetColorAndOpacity(FSlateColor(BarColor));
        StateText->SetVisibility(Label.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
    }

    SetRenderOpacity(bDead ? DeadRenderOpacity : 1.0f);
}
