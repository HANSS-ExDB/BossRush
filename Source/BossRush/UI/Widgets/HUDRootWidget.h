// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "HUDRootWidget.generated.h"

class UMainHUDWidget;
class UResultScreenWidget;
class UHBScreenWidget;
class UWidgetSwitcher;

// 열린 화면이 바뀜. 닫혀서 열린 화면이 없으면 nullptr
DECLARE_MULTICAST_DELEGATE_OneParam(FOnOpenScreenChanged, UHBScreenWidget*);

/*
HUD 전체를 담는 최상위 위젯 베이스 클래스. (WBP_HUDRoot의 부모)
전투 HUD 층(CombatLayer)과 화면 전환 층(ScreenSwitcher)을 갖고, 지금 어떤 화면을 보여 줄지 정한다.
화면은 한 번에 하나만 열리고, 열려 있는 동안 전투 HUD는 숨긴다.
커서와 입력 모드는 AHUDManager가 OnOpenScreenChanged를 받아 바꾼다.
*/
UCLASS(Abstract)
class BOSSRUSH_API UHUDRootWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // ScreenSwitcher의 자식인 화면을 연다. 다른 화면이 열려 있으면 먼저 닫는다
    UFUNCTION(BlueprintCallable, Category = "UI|Screen")
    void OpenScreen(UHBScreenWidget* InScreen);

    // 열린 화면을 닫고 전투 HUD로 돌아간다
    UFUNCTION(BlueprintCallable, Category = "UI|Screen")
    void CloseScreen();

    UFUNCTION(BlueprintPure, Category = "UI|Screen")
    UHBScreenWidget* GetOpenScreen() const
    {
        return OpenedScreen;
    }

    UFUNCTION(BlueprintPure, Category = "UI")
    UMainHUDWidget* GetCombatLayer() const
    {
        return CombatLayer;
    }

    // 결과 화면 (WBP에 ResultScreen이 없으면 nullptr)
    UFUNCTION(BlueprintPure, Category = "UI|Screen")
    UResultScreenWidget* GetResultScreen() const
    {
        return ResultScreen;
    }

    FOnOpenScreenChanged OnOpenScreenChanged;

protected:
    virtual void NativeOnInitialized() override;

    // WBP_MainHUD 인스턴스를 이 이름으로 배치
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UMainHUDWidget> CombatLayer;

    // 결과·정비·인벤토리 화면을 자식으로 넣는 전환 층. CombatLayer보다 위에 둔다
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UWidgetSwitcher> ScreenSwitcher;

    // WBP_ResultScreen 인스턴스를 이 이름으로 ScreenSwitcher 안에 배치
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UResultScreenWidget> ResultScreen;

private:
    void HandleCloseRequested(UHBScreenWidget* InScreen);

    UPROPERTY(Transient)
    TObjectPtr<UHBScreenWidget> OpenedScreen;

    // 화면을 열기 전 전투 HUD의 표시 상태 (닫을 때 되돌린다)
    ESlateVisibility CombatLayerVisibility = ESlateVisibility::SelfHitTestInvisible;
};
