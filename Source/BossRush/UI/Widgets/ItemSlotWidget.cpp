// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Widgets/ItemSlotWidget.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Loot/HBItemDefinition.h"

FItemSlotViewData FItemSlotViewData::FromDefinition(const UHBItemDefinition& InDefinition, int32 InCount)
{
    FItemSlotViewData Data;
    Data.ItemId = InDefinition.ItemId;
    Data.ItemName = InDefinition.ItemName;
    Data.ItemType = InDefinition.ItemType;
    Data.Rarity = InDefinition.Rarity;
    Data.Icon = InDefinition.Icon;
    Data.Count = InCount;
    return Data;
}

UItemSlotWidget::UItemSlotWidget(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    RarityColors.Add(EHBItemRarity::Common, FLinearColor::FromSRGBColor(FColor(228, 228, 228)));
    RarityColors.Add(EHBItemRarity::Uncommon, FLinearColor::FromSRGBColor(FColor(126, 211, 134)));
    RarityColors.Add(EHBItemRarity::Rare, FLinearColor::FromSRGBColor(FColor(111, 180, 255)));
    RarityColors.Add(EHBItemRarity::Epic, FLinearColor::FromSRGBColor(FColor(201, 139, 255)));
    RarityColors.Add(EHBItemRarity::Legendary, FLinearColor::FromSRGBColor(FColor(250, 176, 20)));
}

void UItemSlotWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    if (SlotButton)
    {
        SlotButton->OnClicked.AddUniqueDynamic(this, &UItemSlotWidget::HandleSlotButtonClicked);
    }
}

void UItemSlotWidget::SetItem(const FItemSlotViewData& InItem)
{
    CurrentItem = InItem;

    if (ItemIcon)
    {
        const bool bHasIcon = !InItem.Icon.IsNull();
        ItemIcon->SetVisibility(bHasIcon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
        if (bHasIcon)
        {
            // 아직 메모리에 없으면 비동기로 읽은 뒤 표시된다
            // 원본 비율을 지키도록 크기를 텍스처에 맞춘다. 칸에 맞추는 것은 WBP에서 감싼 ScaleBox가 한다
            ItemIcon->SetBrushFromSoftTexture(InItem.Icon, true);
        }
    }

    if (ItemNameText)
    {
        ItemNameText->SetText(InItem.ItemName.IsEmpty() ? FText::FromName(InItem.ItemId) : InItem.ItemName);
        const FLinearColor* RarityColor = RarityColors.Find(InItem.Rarity);
        ItemNameText->SetColorAndOpacity(RarityColor ? *RarityColor : FLinearColor::White);
    }

    if (ItemCountText)
    {
        const bool bShowCount = InItem.ItemType != EHBItemType::Weapon && InItem.ItemType != EHBItemType::Mod;
        ItemCountText->SetVisibility(bShowCount ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
        ItemCountText->SetText(FText::AsNumber(FMath::Max(InItem.Count, 0)));
    }
}

void UItemSlotWidget::HandleSlotButtonClicked()
{
    OnItemSlotClicked.Broadcast(CurrentItem);
}
