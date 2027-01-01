// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Widgets/InteractPromptWidget.h"
#include "Components/TextBlock.h"

void UInteractPromptWidget::NativeConstruct()
{
    Super::NativeConstruct();

    // 시작 상태: 대상이 잡히기 전까지 숨김
    HidePrompt();
}

void UInteractPromptWidget::ShowPrompt(const FText& InKeyText, const FText& InPromptText)
{
    // 상호작용할 수 없는 대상은 빈 문구를 준다 (열 수 없는 보상 상자 등)
    if (InPromptText.IsEmpty())
    {
        HidePrompt();
        return;
    }

    if (KeyText)
    {
        KeyText->SetText(InKeyText);
    }

    if (KeyBox)
    {
        KeyBox->SetVisibility(InKeyText.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
    }

    if (PromptText)
    {
        PromptText->SetText(InPromptText);
    }

    SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UInteractPromptWidget::HidePrompt()
{
    SetVisibility(ESlateVisibility::Collapsed);
}
