// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Widgets/HBScreenWidget.h"

void UHBScreenWidget::NotifyScreenOpened()
{
    NativeOnScreenOpened();
    BP_OnScreenOpened();
}

void UHBScreenWidget::NotifyScreenClosed()
{
    NativeOnScreenClosed();
    BP_OnScreenClosed();
}

void UHBScreenWidget::RequestClose()
{
    OnCloseRequested.Broadcast(this);
}
