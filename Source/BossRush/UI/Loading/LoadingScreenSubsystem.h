// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "LoadingScreenSubsystem.generated.h"

class IInputProcessor;
class SWidget;
class ULoadingScreenWidget;
class UWorld;
struct FWorldContext;

/*
맵 이동 중 로딩 화면을 띄우고 내리는 서브시스템.
맵이 바뀌면 HUD와 일반 위젯은 사라지므로, 맵 이동에도 유지되는 GameInstance와 게임 뷰포트가 화면을 소유한다.
엔진의 맵 이동 이벤트를 직접 듣기 때문에 다른 파트가 이 클래스를 부를 필요는 없다.
화면은 로컬 플레이어가 새 맵에서 플레이할 준비가 되면 내려간다. 다른 팀원의 로딩은 기다리지 않는다.
틱은 화면이 떠 있는 동안에만 돈다.
*/
UCLASS(Config = Game)
class BOSSRUSH_API ULoadingScreenSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    ULoadingScreenSubsystem();

    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    // 맵 이동 없이 화면만 InSeconds초 동안 띄워 본다 (디자인 확인용)
    UFUNCTION(BlueprintCallable, Category = "Loading")
    void PreviewLoadingScreen(FName InMapName, float InSeconds);

    UFUNCTION(BlueprintPure, Category = "Loading")
    bool IsLoadingScreenShown() const
    {
        return LoadingWidget != nullptr;
    }

protected:
    // 기본값 /Game/UI/WBP_LoadingScreen. 아래 값은 모두 DefaultGame.ini에서 바꿀 수 있다
    // ([/Script/BossRush.LoadingScreenSubsystem])
    UPROPERTY(Config)
    TSoftClassPtr<ULoadingScreenWidget> LoadingWidgetClass;

    // 로딩이 금방 끝나도 화면이 번쩍이지 않게 유지하는 최소 시간 (초)
    UPROPERTY(Config)
    float MinDisplayTime = 1.5f;

    // 맵을 불러온 뒤 폰이 생기기를 기다리는 최대 시간 (초). 폰이 없는 메뉴 맵에서 멈추지 않게 한다
    UPROPERTY(Config)
    float PawnWaitTime = 3.0f;

    // 맵을 불러온 뒤 준비가 끝나지 않아도 화면을 내리는 시간 (초)
    UPROPERTY(Config)
    float ReadyTimeout = 20.0f;

    UPROPERTY(Config)
    float FadeOutTime = 0.35f;

private:
    // 일반 맵 이동 (OpenLevel, 서버 접속, Non-seamless ServerTravel)
    void HandlePreLoadMap(const FWorldContext& InWorldContext, const FString& InMapName);

    // Seamless travel
    void HandleSeamlessTravelStart(UWorld* InCurrentWorld, const FString& InMapName);

    bool ShowLoadingScreen(const FString& InMapPath);
    void RemoveLoadingScreen();

    bool TickLoadingScreen(float InDeltaTime);
    void UpdateTargetProgress(double InNow);
    bool IsMapReady(double InNow) const;

    void SetInputBlocked(bool bInBlocked);

    UPROPERTY(Transient)
    TSubclassOf<ULoadingScreenWidget> LoadedWidgetClass;

    UPROPERTY(Transient)
    TObjectPtr<ULoadingScreenWidget> LoadingWidget;

    // 뷰포트에 넣은 Slate 위젯 (제거할 때 필요)
    TSharedPtr<SWidget> ViewportContent;
    TSharedPtr<IInputProcessor> InputBlocker;

    FTSTicker::FDelegateHandle TickerHandle;

    // 불러오는 맵의 패키지 경로 (진행률 조회용)
    FString LoadingMapPath;

    double ShownTime = 0.0;

    // 맵 불러오기가 끝난 시각. 0이면 아직 불러오는 중
    double MapLoadedTime = 0.0;

    double NextProgressQueryTime = 0.0;
    float TargetProgress = 0.0f;
    float DisplayedProgress = 0.0f;
    float FadeElapsed = 0.0f;
    bool bFadingOut = false;

    // 0보다 크면 미리보기 중 (맵 이동 없음)
    float PreviewDuration = 0.0f;
};
