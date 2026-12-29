// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateTypes.h"
#include "UI/Widgets/HBScreenWidget.h"
#include "UI/Widgets/ItemSlotWidget.h"
#include "UI/Widgets/ResultSummaryWidget.h"
#include "ResultScreenWidget.generated.h"

class UButton;
class UItemListWidget;
class UTextBlock;

/*
러시가 끝나면 뜨는 결과 화면 베이스 클래스. (WBP_ResultScreen의 부모)
요약(SummaryPanel)과 개인 보상 목록(RewardList), 허브로 버튼을 담는다.
열고 닫는 것은 UHUDRootWidget이, 값을 모으는 것은 AHUDManager가 한다.
*/
UCLASS(Abstract)
class BOSSRUSH_API UResultScreenWidget : public UHBScreenWidget
{
    GENERATED_BODY()

public:
    UResultScreenWidget(const FObjectInitializer& ObjectInitializer);

    UFUNCTION(BlueprintCallable, Category = "UI|Result")
    void SetResult(const FRushResultViewData& InResult, const TArray<FItemSlotViewData>& InRewards);

protected:
    virtual void NativeOnInitialized() override;

    // WBP_ResultSummary 인스턴스를 이 이름으로 배치
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UResultSummaryWidget> SummaryPanel;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> HubButton;

    // WBP_ItemList 인스턴스를 이 이름으로 배치
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UItemListWidget> RewardList;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> RewardTitleText;

    UPROPERTY(EditDefaultsOnly, Category = "UI|Result")
    FText ClearedRewardTitle;

    // 실패하면 재료 일부만 가져간다
    UPROPERTY(EditDefaultsOnly, Category = "UI|Result")
    FText FailedRewardTitle;

    // 켜면 실패했을 때 허브로 버튼을 아래 스타일로 바꾼다. 끄면 항상 WBP의 버튼 스타일을 쓴다
    UPROPERTY(EditDefaultsOnly, Category = "UI|Result")
    bool bUseFailedButtonStyle = false;

    UPROPERTY(EditDefaultsOnly, Category = "UI|Result", meta = (EditCondition = "bUseFailedButtonStyle"))
    FButtonStyle FailedButtonStyle;

private:
    UFUNCTION()
    void HandleHubButtonClicked();

    // WBP에서 지정한 원래 버튼 스타일
    FButtonStyle DefaultButtonStyle;
};
