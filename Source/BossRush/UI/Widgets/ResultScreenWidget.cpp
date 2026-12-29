// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Widgets/ResultScreenWidget.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "UI/Widgets/ItemListWidget.h"

UResultScreenWidget::UResultScreenWidget(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    ClearedRewardTitle = NSLOCTEXT("HBResult", "ClearedRewardTitle", "획득한 보상");
    FailedRewardTitle = NSLOCTEXT("HBResult", "FailedRewardTitle", "가져가는 재료");
}

void UResultScreenWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    if (HubButton)
    {
        DefaultButtonStyle = HubButton->GetStyle();
        HubButton->OnClicked.AddUniqueDynamic(this, &UResultScreenWidget::HandleHubButtonClicked);
    }
}

void UResultScreenWidget::SetResult(const FRushResultViewData& InResult, const TArray<FItemSlotViewData>& InRewards)
{
    if (SummaryPanel)
    {
        SummaryPanel->SetResult(InResult);
    }

    if (RewardTitleText)
    {
        RewardTitleText->SetText(InResult.bCleared ? ClearedRewardTitle : FailedRewardTitle);
    }

    if (RewardList)
    {
        RewardList->SetItems(InRewards);
    }

    if (HubButton)
    {
        HubButton->SetStyle(!InResult.bCleared && bUseFailedButtonStyle ? FailedButtonStyle : DefaultButtonStyle);
    }
}

void UResultScreenWidget::HandleHubButtonClicked()
{
    // Result → Hub 복귀가 Core에 생기면 AHUDManager에서 그 요청으로 잇는다. 지금은 화면만 닫는다
    RequestClose();
}
