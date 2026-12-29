// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Widgets/ItemListWidget.h"
#include "Components/PanelWidget.h"

DEFINE_LOG_CATEGORY_STATIC(LogItemListWidget, Log, All);

void UItemListWidget::SetItems(const TArray<FItemSlotViewData>& InItems)
{
    if (EmptyIndicator)
    {
        EmptyIndicator->SetVisibility(InItems.IsEmpty() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    }

    if (!ItemPanel)
    {
        return;
    }

    ItemPanel->ClearChildren();

    if (InItems.IsEmpty())
    {
        return;
    }

    if (!ItemSlotWidgetClass)
    {
        UE_LOG(LogItemListWidget, Warning, TEXT("%s: ItemSlotWidgetClass가 지정되지 않았습니다."), *GetName());
        return;
    }

    for (const FItemSlotViewData& Item : InItems)
    {
        UItemSlotWidget* ItemSlot = CreateWidget<UItemSlotWidget>(this, ItemSlotWidgetClass);
        if (!ItemSlot)
        {
            continue;
        }

        ItemPanel->AddChild(ItemSlot);
        ItemSlot->SetItem(Item);
        ItemSlot->OnItemSlotClicked.AddUObject(this, &UItemListWidget::HandleItemSlotClicked);
    }
}

void UItemListWidget::HandleItemSlotClicked(const FItemSlotViewData& InItem)
{
    OnItemClicked.Broadcast(InItem);
}
