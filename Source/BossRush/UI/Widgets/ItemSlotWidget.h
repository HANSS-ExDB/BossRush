// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Types/HBItemTypes.h"
#include "ItemSlotWidget.generated.h"

class UButton;
class UHBItemDefinition;
class UImage;
class UTextBlock;
class UTexture2D;

// 아이템 한 칸에 그릴 내용
USTRUCT(BlueprintType)
struct FItemSlotViewData
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI|Item")
    FName ItemId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI|Item")
    FText ItemName;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI|Item")
    EHBItemType ItemType = EHBItemType::Material;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI|Item")
    EHBItemRarity Rarity = EHBItemRarity::Common;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI|Item")
    TSoftObjectPtr<UTexture2D> Icon;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI|Item")
    int32 Count = 1;

    // Loot 파트의 아이템 정의와 개수로 만든다
    static FItemSlotViewData FromDefinition(const UHBItemDefinition& InDefinition, int32 InCount);
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnItemSlotClicked, const FItemSlotViewData&);

/*
아이템 한 칸 위젯 베이스 클래스. (WBP_ItemSlot의 부모)
아이콘, 이름, 개수를 그리고 클릭을 알린다. 이름은 희귀도 색으로 칠한다.
*/
UCLASS(Abstract)
class BOSSRUSH_API UItemSlotWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UItemSlotWidget(const FObjectInitializer& ObjectInitializer);

    UFUNCTION(BlueprintCallable, Category = "UI|Item")
    void SetItem(const FItemSlotViewData& InItem);

    FOnItemSlotClicked OnItemSlotClicked;

protected:
    virtual void NativeOnInitialized() override;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UImage> ItemIcon;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> ItemNameText;

    // 무기와 모드는 하나씩 세므로 개수를 숨긴다
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> ItemCountText;

    // 누를 수 있는 칸에만 배치 (결과 화면에서는 없어도 된다)
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UButton> SlotButton;

    UPROPERTY(EditDefaultsOnly, Category = "UI|Item")
    TMap<EHBItemRarity, FLinearColor> RarityColors;

private:
    UFUNCTION()
    void HandleSlotButtonClicked();

    UPROPERTY(Transient)
    FItemSlotViewData CurrentItem;
};
