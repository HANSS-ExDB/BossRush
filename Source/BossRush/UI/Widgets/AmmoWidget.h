// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "AmmoWidget.generated.h"

class UTextBlock;
class UWidget;

/*
로컬 플레이어 탄약 위젯 베이스 클래스. (WBP_Ammo의 부모)
탄창 잔탄, 예비 탄약, 무기 아이콘, 재장전 중 표시를 가진다.
무기 아이콘과 재장전 표시는 WBP에서 같은 위치·같은 크기로 겹쳐 두고, 재장전 중에만 서로 바뀌어 보인다.
UMainHUDWidget이 BindWidget으로 포함하고, 값은 UpdateAmmo/SetReloading으로만 받는다. Tick 폴링은 하지 않는다.
*/
UCLASS(Abstract)
class BOSSRUSH_API UAmmoWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "HUD|Ammo")
    void UpdateAmmo(int32 InCurrent, int32 InReserve);

    UFUNCTION(BlueprintCallable, Category = "HUD|Ammo")
    void SetReloading(bool bInReloading);

protected:
    virtual void NativeConstruct() override;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> AmmoCurrentText;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> AmmoReserveText;

    // 평소에 보이는 무기 아이콘. 재장전 중에는 숨긴다
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UWidget> WeaponIcon;

    // 재장전 중에만 보이는 표시 (로딩 아이콘 등). WeaponIcon과 같은 자리에 겹쳐 둔다
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UWidget> ReloadIndicator;
};
