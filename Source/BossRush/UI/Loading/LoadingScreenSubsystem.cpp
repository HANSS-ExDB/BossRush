// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Loading/LoadingScreenSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Misc/PackageName.h"
#include "UI/Widgets/LoadingScreenWidget.h"
#include "UObject/UObjectGlobals.h"
#include "Widgets/SWidget.h"
#include "WorldPartition/WorldPartitionSubsystem.h"

DEFINE_LOG_CATEGORY_STATIC(LogLoadingScreen, Log, All);

namespace LoadingScreen
{
    // HUD를 포함한 모든 뷰포트 위젯보다 위
    constexpr int32 ViewportZOrder = 10000;

    // GetAsyncLoadPercentage는 비싼 함수라 이 간격으로만 부른다 (초)
    constexpr double ProgressQueryInterval = 0.1;

    // 맵 파일을 다 불러왔을 때의 진행률. 나머지는 폰 생성과 스트리밍을 기다리는 구간
    constexpr float MapLoadedProgress = 0.9f;

    // 진행률 바가 목표값을 따라가는 속도 (초당 비율)
    constexpr float ProgressFillSpeed = 1.5f;
}

// 로딩 화면이 떠 있는 동안 게임 입력을 막는다
class FLoadingScreenInputBlocker : public IInputProcessor
{
public:
    virtual void Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor) override
    {
    }

    virtual bool HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override
    {
        return true;
    }

    virtual bool HandleAnalogInputEvent(FSlateApplication& SlateApp, const FAnalogInputEvent& InAnalogInputEvent) override
    {
        return true;
    }

    virtual bool HandleMouseMoveEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override
    {
        return true;
    }

    virtual bool HandleMouseButtonDownEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override
    {
        return true;
    }

    virtual bool HandleMouseButtonDoubleClickEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override
    {
        return true;
    }

    // 키·버튼을 떼는 이벤트는 막지 않는다. 막으면 이동 전에 누르던 키가 눌린 채로 남는다
};

ULoadingScreenSubsystem::ULoadingScreenSubsystem()
{
    LoadingWidgetClass = TSoftClassPtr<ULoadingScreenWidget>(FSoftObjectPath(TEXT("/Game/UI/WBP/WBP_LoadingScreen.WBP_LoadingScreen_C")));
}

bool ULoadingScreenSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
    return !IsRunningDedicatedServer() && Super::ShouldCreateSubsystem(Outer);
}

void ULoadingScreenSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    // 맵 이동이 시작된 뒤에 불러오면 늦으므로 미리 불러 둔다
    LoadedWidgetClass = LoadingWidgetClass.LoadSynchronous();
    if (!LoadedWidgetClass)
    {
        UE_LOG(LogLoadingScreen, Warning, TEXT("로딩 화면 위젯이 없습니다: %s"), *LoadingWidgetClass.ToString());
    }

    FCoreUObjectDelegates::PreLoadMapWithContext.AddUObject(this, &ULoadingScreenSubsystem::HandlePreLoadMap);
    FWorldDelegates::OnSeamlessTravelStart.AddUObject(this, &ULoadingScreenSubsystem::HandleSeamlessTravelStart);
}

void ULoadingScreenSubsystem::Deinitialize()
{
    FCoreUObjectDelegates::PreLoadMapWithContext.RemoveAll(this);
    FWorldDelegates::OnSeamlessTravelStart.RemoveAll(this);
    RemoveLoadingScreen();

    Super::Deinitialize();
}

void ULoadingScreenSubsystem::PreviewLoadingScreen(FName InMapName, float InSeconds)
{
    // 실제 로딩 화면이 떠 있으면 건드리지 않는다
    if (LoadingWidget && PreviewDuration <= 0.0f)
    {
        return;
    }

    if (ShowLoadingScreen(InMapName.ToString()))
    {
        PreviewDuration = FMath::Max(InSeconds, 0.1f);
    }
}

void ULoadingScreenSubsystem::HandlePreLoadMap(const FWorldContext& InWorldContext, const FString& InMapName)
{
    // PIE에서는 창마다 GameInstance가 따로 있으므로 자기 것만 처리
    if (InWorldContext.OwningGameInstance != GetGameInstance())
    {
        return;
    }

    if (ShowLoadingScreen(InMapName) && FSlateApplication::IsInitialized())
    {
        // 이 뒤로는 불러오기가 끝날 때까지 게임 스레드가 멈추므로 화면을 지금 한 번 그려 둔다
        FSlateApplication::Get().Tick();
    }
}

void ULoadingScreenSubsystem::HandleSeamlessTravelStart(UWorld* InCurrentWorld, const FString& InMapName)
{
    if (InCurrentWorld && InCurrentWorld->GetGameInstance() == GetGameInstance())
    {
        ShowLoadingScreen(InMapName);
    }
}

bool ULoadingScreenSubsystem::ShowLoadingScreen(const FString& InMapPath)
{
    UGameInstance* GameInstance = GetGameInstance();
    UGameViewportClient* GameViewport = GameInstance ? GameInstance->GetGameViewportClient() : nullptr;
    if (!GameViewport || !LoadedWidgetClass)
    {
        return false;
    }

    if (!LoadingWidget)
    {
        LoadingWidget = CreateWidget<ULoadingScreenWidget>(GameInstance, LoadedWidgetClass);
        if (!LoadingWidget)
        {
            return false;
        }

        // AddToViewport로 넣은 위젯은 맵이 바뀔 때 제거되므로 뷰포트에 직접 넣는다
        ViewportContent = LoadingWidget->TakeWidget();
        GameViewport->AddViewportWidgetContent(ViewportContent.ToSharedRef(), LoadingScreen::ViewportZOrder);
    }

    SetInputBlocked(true);

    LoadingMapPath = UWorld::RemovePIEPrefix(InMapPath);
    ShownTime = FPlatformTime::Seconds();
    MapLoadedTime = 0.0;
    NextProgressQueryTime = 0.0;
    TargetProgress = 0.0f;
    DisplayedProgress = 0.0f;
    FadeElapsed = 0.0f;
    bFadingOut = false;
    PreviewDuration = 0.0f;

    LoadingWidget->SetRenderOpacity(1.0f);
    LoadingWidget->SetupForMap(FName(*FPackageName::GetShortName(LoadingMapPath)));

    if (!TickerHandle.IsValid())
    {
        TickerHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &ULoadingScreenSubsystem::TickLoadingScreen));
    }

    return true;
}

void ULoadingScreenSubsystem::RemoveLoadingScreen()
{
    if (TickerHandle.IsValid())
    {
        FTSTicker::RemoveTicker(TickerHandle);
        TickerHandle.Reset();
    }

    SetInputBlocked(false);

    if (ViewportContent.IsValid())
    {
        const UGameInstance* GameInstance = GetGameInstance();
        if (UGameViewportClient* GameViewport = GameInstance ? GameInstance->GetGameViewportClient() : nullptr)
        {
            GameViewport->RemoveViewportWidgetContent(ViewportContent.ToSharedRef());
        }

        ViewportContent.Reset();
    }

    LoadingWidget = nullptr;
    PreviewDuration = 0.0f;
}

bool ULoadingScreenSubsystem::TickLoadingScreen(float InDeltaTime)
{
    if (!LoadingWidget)
    {
        RemoveLoadingScreen();
        return false;
    }

    // 맵을 불러온 직후의 긴 프레임에서 연출이 한 번에 끝나지 않게 제한
    const float DeltaTime = FMath::Min(InDeltaTime, 0.1f);

    if (bFadingOut)
    {
        FadeElapsed += DeltaTime;
        const float Alpha = FadeOutTime > 0.0f ? FadeElapsed / FadeOutTime : 1.0f;
        if (Alpha >= 1.0f)
        {
            RemoveLoadingScreen();
            return false;
        }

        LoadingWidget->SetRenderOpacity(1.0f - Alpha);
        return true;
    }

    UpdateTargetProgress(FPlatformTime::Seconds());

    DisplayedProgress = FMath::FInterpConstantTo(DisplayedProgress, TargetProgress, DeltaTime, LoadingScreen::ProgressFillSpeed);
    LoadingWidget->SetProgress(DisplayedProgress);

    // 바가 끝까지 찬 것을 보여준 다음 내린다. 입력은 이때부터 돌려준다
    if (DisplayedProgress >= 1.0f)
    {
        bFadingOut = true;
        SetInputBlocked(false);
    }

    return true;
}

void ULoadingScreenSubsystem::UpdateTargetProgress(double InNow)
{
    const double Elapsed = InNow - ShownTime;

    if (PreviewDuration > 0.0f)
    {
        TargetProgress = FMath::Min(static_cast<float>(Elapsed / PreviewDuration), 1.0f);
        return;
    }

    const UGameInstance* GameInstance = GetGameInstance();
    const UWorld* World = GameInstance ? GameInstance->GetWorld() : nullptr;
    if (!World)
    {
        return;
    }

    if (World->IsInSeamlessTravel())
    {
        if (InNow < NextProgressQueryTime)
        {
            return;
        }
        NextProgressQueryTime = InNow + LoadingScreen::ProgressQueryInterval;

        FString PackageName = LoadingMapPath;
#if WITH_EDITOR
        // PIE에서는 맵 패키지 이름 앞에 UEDPIE_n_이 붙는다
        const FWorldContext* WorldContext = GameInstance->GetWorldContext();
        if (WorldContext && WorldContext->WorldType == EWorldType::PIE)
        {
            PackageName = UWorld::ConvertToPIEPackageName(LoadingMapPath, WorldContext->PIEInstance);
        }
#endif

        // 아직 요청 전이면 -1. 진행률이 뒤로 가지 않게 한다
        const float LoadPercent = GetAsyncLoadPercentage(FName(*PackageName));
        TargetProgress = FMath::Max(TargetProgress, LoadPercent / 100.0f * LoadingScreen::MapLoadedProgress);
        return;
    }

    // 여기부터는 맵 파일을 다 불러온 상태. 일반 맵 이동은 불러오는 동안 이 함수가 불리지 않는다
    if (MapLoadedTime <= 0.0)
    {
        MapLoadedTime = InNow;
    }

    const bool bCanHide = Elapsed >= MinDisplayTime && IsMapReady(InNow);
    TargetProgress = bCanHide ? 1.0f : LoadingScreen::MapLoadedProgress;
}

bool ULoadingScreenSubsystem::IsMapReady(double InNow) const
{
    const double WaitTime = InNow - MapLoadedTime;
    if (WaitTime >= ReadyTimeout)
    {
        UE_LOG(LogLoadingScreen, Warning, TEXT("%s: %.0f초 안에 준비가 끝나지 않아 로딩 화면을 내립니다."), *LoadingMapPath, ReadyTimeout);
        return true;
    }

    const UGameInstance* GameInstance = GetGameInstance();
    const UWorld* World = GameInstance ? GameInstance->GetWorld() : nullptr;

    // 클라이언트는 GameState가 복제돼야 BeginPlay가 시작된다
    if (!World || !World->HasBegunPlay() || !World->GetGameState())
    {
        return false;
    }

    const APlayerController* PlayerController = GameInstance->GetFirstLocalPlayerController();
    if (!PlayerController)
    {
        return false;
    }

    if (!PlayerController->GetPawn() && WaitTime < PawnWaitTime)
    {
        return false;
    }

    // World Partition 맵은 플레이어 주변 셀까지 불러와야 바닥이 빈 채로 보이지 않는다
    UWorldPartitionSubsystem* WorldPartitionSubsystem = World->GetSubsystem<UWorldPartitionSubsystem>();
    return !WorldPartitionSubsystem || WorldPartitionSubsystem->IsAllStreamingCompleted();
}

void ULoadingScreenSubsystem::SetInputBlocked(bool bInBlocked)
{
    if (bInBlocked == InputBlocker.IsValid() || !FSlateApplication::IsInitialized())
    {
        return;
    }

    if (!bInBlocked)
    {
        FSlateApplication::Get().UnregisterInputPreProcessor(InputBlocker);
        InputBlocker.Reset();
        return;
    }

    // 에디터에서 막으면 에디터 조작까지 막히므로 실제 게임에서만 막는다
    if (!GIsEditor)
    {
        InputBlocker = MakeShared<FLoadingScreenInputBlocker>();
        FSlateApplication::Get().RegisterInputPreProcessor(InputBlocker);
    }
}
