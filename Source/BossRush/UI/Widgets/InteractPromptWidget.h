// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InteractPromptWidget.generated.h"

class UTextBlock;
class UWidget;

/*
상호작용 안내 문구 위젯 베이스 클래스. (WBP_InteractPrompt의 부모)
"[키] 문구" 한 줄을 크로스헤어 아래에 보여 준다. (예: [E] 보상 상자 열기)
UMainHUDWidget이 포함하고, 값은 ShowPrompt/HidePrompt로만 받는다. Tick 폴링은 하지 않는다.
*/
UCLASS(Abstract)
class BOSSRUSH_API UInteractPromptWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // 키와 문구를 넣고 표시. 문구가 비어 있으면 숨기고, 키가 비어 있으면 키 칸만 뺀다
    UFUNCTION(BlueprintCallable, Category = "HUD|Interact")
    void ShowPrompt(const FText& InKeyText, const FText& InPromptText);

    UFUNCTION(BlueprintCallable, Category = "HUD|Interact")
    void HidePrompt();

protected:
    virtual void NativeConstruct() override;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> KeyText;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> PromptText;

    // 키 칸 전체 (배경 + KeyText). 키를 읽지 못했을 때 통째로 숨긴다
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UWidget> KeyBox;
};
