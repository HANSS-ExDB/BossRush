// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Widgets/HUDRootWidget.h"
#include "Components/WidgetSwitcher.h"
#include "UI/Widgets/HBScreenWidget.h"
#include "UI/Widgets/MainHUDWidget.h"
#include "UI/Widgets/ResultScreenWidget.h"

DEFINE_LOG_CATEGORY_STATIC(LogHUDRootWidget, Log, All);

void UHUDRootWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    if (!ScreenSwitcher)
    {
        return;
    }

    ScreenSwitcher->SetVisibility(ESlateVisibility::Collapsed);

    // 화면이 늘어나도 여기는 고치지 않도록 전환 층의 자식을 모두 연결한다
    for (int32 Index = 0; Index < ScreenSwitcher->GetNumWidgets(); ++Index)
    {
        if (UHBScreenWidget* Screen = Cast<UHBScreenWidget>(ScreenSwitcher->GetWidgetAtIndex(Index)))
        {
            Screen->OnCloseRequested.AddUObject(this, &UHUDRootWidget::HandleCloseRequested);
        }
    }
}

void UHUDRootWidget::OpenScreen(UHBScreenWidget* InScreen)
{
    if (!InScreen || !ScreenSwitcher || OpenedScreen == InScreen)
    {
        return;
    }

    if (!ScreenSwitcher->HasChild(InScreen))
    {
        UE_LOG(LogHUDRootWidget, Warning, TEXT("%s: %s이(가) ScreenSwitcher의 자식이 아니라서 열 수 없습니다."), *GetName(), *InScreen->GetName());
        return;
    }

    if (OpenedScreen)
    {
        OpenedScreen->NotifyScreenClosed();
    }
    else if (CombatLayer)
    {
        CombatLayerVisibility = CombatLayer->GetVisibility();
        CombatLayer->SetVisibility(ESlateVisibility::Collapsed);
    }

    OpenedScreen = InScreen;
    ScreenSwitcher->SetActiveWidget(InScreen);
    ScreenSwitcher->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    InScreen->NotifyScreenOpened();
    OnOpenScreenChanged.Broadcast(InScreen);
}

void UHUDRootWidget::CloseScreen()
{
    if (!OpenedScreen)
    {
        return;
    }

    UHBScreenWidget* ClosedScreen = OpenedScreen;
    OpenedScreen = nullptr;

    if (ScreenSwitcher)
    {
        ScreenSwitcher->SetVisibility(ESlateVisibility::Collapsed);
    }

    if (CombatLayer)
    {
        CombatLayer->SetVisibility(CombatLayerVisibility);
    }

    ClosedScreen->NotifyScreenClosed();
    OnOpenScreenChanged.Broadcast(nullptr);
}

void UHUDRootWidget::HandleCloseRequested(UHBScreenWidget* InScreen)
{
    if (InScreen == OpenedScreen)
    {
        CloseScreen();
    }
}
