// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Widgets/LoadingScreenWidget.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"

DEFINE_LOG_CATEGORY_STATIC(LogLoadingScreenWidget, Log, All);

ULoadingScreenWidget::ULoadingScreenWidget(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    // 기본 문구. WBP_LoadingScreen의 Class Defaults에서 바꿀 수 있다
    DefaultMapInfo.Title = NSLOCTEXT("LoadingScreen", "DefaultTitle", "불러오는 중");

    Tips.Add(NSLOCTEXT("LoadingScreen", "TipWeakPoint", "보스의 약점은 노출된 동안에만 큰 피해를 줍니다."));
    Tips.Add(NSLOCTEXT("LoadingScreen", "TipRevive", "쓰러진 팀원은 가까이에서 상호작용 키를 누르고 있으면 일으킬 수 있습니다."));
    Tips.Add(NSLOCTEXT("LoadingScreen", "TipDownCount", "보스전에서 여러 번 쓰러지면 소생할 기회 없이 사망합니다."));
}

void ULoadingScreenWidget::SetupForMap(FName InMapName)
{
    const FLoadingScreenMapInfo* FoundInfo = nullptr;
    if (MapInfoTable)
    {
        // 테스트 맵처럼 행이 없는 것은 정상이므로 경고하지 않는다
        FoundInfo = MapInfoTable->FindRow<FLoadingScreenMapInfo>(InMapName, TEXT("LoadingScreen"), false);
    }
    else
    {
        UE_LOG(LogLoadingScreenWidget, Warning, TEXT("%s: MapInfoTable이 지정되지 않아 기본 내용을 표시합니다."), *GetClass()->GetName());
    }

    const FLoadingScreenMapInfo& Info = FoundInfo ? *FoundInfo : DefaultMapInfo;

    if (MapNameText)
    {
        MapNameText->SetText(Info.Title);
    }

    if (MapDescriptionText)
    {
        MapDescriptionText->SetText(Info.Description);
        MapDescriptionText->SetVisibility(Info.Description.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
    }

    if (BackgroundImage && Info.Background)
    {
        BackgroundImage->SetBrushFromTexture(Info.Background);
    }

    if (TipText)
    {
        TipText->SetText(Tips.IsEmpty() ? FText::GetEmpty() : Tips[FMath::RandHelper(Tips.Num())]);
    }

    SetProgress(0.0f);
}

void ULoadingScreenWidget::SetProgress(float InProgress)
{
    const float Clamped = FMath::Clamp(InProgress, 0.0f, 1.0f);

    if (LoadingProgressBar)
    {
        LoadingProgressBar->SetPercent(Clamped);
    }

    if (ProgressText)
    {
        ProgressText->SetText(FText::Format(NSLOCTEXT("LoadingScreen", "ProgressFormat", "{0}%"), FText::AsNumber(FMath::FloorToInt(Clamped * 100.0f))));
    }
}
