// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Widgets/ResultSummaryWidget.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

UResultSummaryWidget::UResultSummaryWidget(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    ClearedStyle.Title = NSLOCTEXT("HBResult", "ClearedTitle", "RUSH CLEAR");
    ClearedStyle.Subtitle = NSLOCTEXT("HBResult", "ClearedSubtitle", "모든 보스를 처치했습니다");
    ClearedStyle.AccentColor = FLinearColor::FromSRGBColor(FColor(250, 176, 20));

    FailedStyle.Title = NSLOCTEXT("HBResult", "FailedTitle", "RUSH FAILED");
    FailedStyle.Subtitle = NSLOCTEXT("HBResult", "FailedSubtitle", "팀원 모두가 쓰러졌습니다");
    FailedStyle.AccentColor = FLinearColor::FromSRGBColor(FColor(255, 118, 108));
}

void UResultSummaryWidget::SetResult(const FRushResultViewData& InResult)
{
    const FRushResultStyle& Style = InResult.bCleared ? ClearedStyle : FailedStyle;

    if (TitleText)
    {
        TitleText->SetText(Style.Title);
    }

    if (SubtitleText)
    {
        SubtitleText->SetText(Style.Subtitle);
    }

    if (ResultIcon)
    {
        if (Style.Icon)
        {
            ResultIcon->SetBrushFromTexture(Style.Icon);
        }
        ResultIcon->SetColorAndOpacity(Style.AccentColor);
    }

    if (TitleLine)
    {
        TitleLine->SetColorAndOpacity(Style.AccentColor);
    }

    if (TimeText)
    {
        TimeText->SetText(FormatElapsedTime(InResult.ElapsedSeconds));
    }

    if (BossCountText)
    {
        BossCountText->SetText(FText::AsNumber(FMath::Max(InResult.DefeatedBossCount, 0)));
    }
}

FText UResultSummaryWidget::FormatElapsedTime(float InSeconds)
{
    if (InSeconds < 0.0f)
    {
        return FText::FromString(TEXT("--:--"));
    }

    const int32 TotalSeconds = FMath::FloorToInt32(InSeconds);
    return FText::FromString(FString::Printf(TEXT("%02d:%02d"), TotalSeconds / 60, TotalSeconds % 60));
}
