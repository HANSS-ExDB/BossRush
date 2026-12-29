// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/Widgets/ItemSlotWidget.h"
#include "ItemListWidget.generated.h"

class UPanelWidget;
class UWidget;

/*
아이템 칸을 줄지어 보여 주는 목록 위젯 베이스 클래스. (WBP_ItemList의 부모)
받은 아이템 수만큼 UItemSlotWidget을 만들어 ItemPanel에 넣고, 칸이 눌리면 위로 알린다.
결과·정비·인벤토리 화면에서 같이 쓴다.
*/
UCLASS(Abstract)
class BOSSRUSH_API UItemListWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // 목록을 통째로 바꾼다
    UFUNCTION(BlueprintCallable, Category = "UI|Item")
    void SetItems(const TArray<FItemSlotViewData>& InItems);

    FOnItemSlotClicked OnItemClicked;

protected:
    // 칸이 쌓이는 부모 패널 (한 줄이면 HorizontalBox, 많으면 WrapBox)
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UPanelWidget> ItemPanel;

    // 아이템이 하나도 없을 때만 보이는 안내
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UWidget> EmptyIndicator;

    // 아이템 한 칸으로 생성할 위젯 (WBP_ItemSlot 지정)
    UPROPERTY(EditDefaultsOnly, Category = "UI|Item")
    TSubclassOf<UItemSlotWidget> ItemSlotWidgetClass;

private:
    void HandleItemSlotClicked(const FItemSlotViewData& InItem);
};
