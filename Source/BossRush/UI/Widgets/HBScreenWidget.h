// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "HBScreenWidget.generated.h"

class UHBScreenWidget;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnScreenCloseRequested, UHBScreenWidget*);

/*
결과·정비·인벤토리 화면의 공통 부모.
열릴 때와 닫힐 때의 처리, 마우스 커서를 띄울지, 닫기 요청을 위로 알리는 기능을 한곳에 둔다.
화면이 스스로 닫히지는 않는다. RequestClose로 알리면 UHUDRootWidget이 닫는다.
*/
UCLASS(Abstract)
class BOSSRUSH_API UHBScreenWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // UHUDRootWidget이 화면을 바꿀 때 부른다
    void NotifyScreenOpened();
    void NotifyScreenClosed();

    // 이 화면을 닫아 달라고 위로 알린다 (버튼 클릭 등)
    UFUNCTION(BlueprintCallable, Category = "UI|Screen")
    void RequestClose();

    // 열려 있는 동안 마우스 커서를 띄우고 게임 입력을 막을지
    UFUNCTION(BlueprintPure, Category = "UI|Screen")
    bool WantsMouseCursor() const
    {
        return bWantsMouseCursor;
    }

    FOnScreenCloseRequested OnCloseRequested;

protected:
    // 자식 클래스가 열고 닫을 때 할 일
    virtual void NativeOnScreenOpened() {}
    virtual void NativeOnScreenClosed() {}

    // WBP에서 등장·퇴장 연출을 넣을 때 쓴다
    UFUNCTION(BlueprintImplementableEvent, Category = "UI|Screen", meta = (DisplayName = "On Screen Opened"))
    void BP_OnScreenOpened();

    UFUNCTION(BlueprintImplementableEvent, Category = "UI|Screen", meta = (DisplayName = "On Screen Closed"))
    void BP_OnScreenClosed();

    UPROPERTY(EditDefaultsOnly, Category = "UI|Screen")
    bool bWantsMouseCursor = true;
};
