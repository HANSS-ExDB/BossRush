// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/HUD/HUDManager.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/PlayerController.h"
#include "UI/Widgets/MainHUDWidget.h"
#include "UI/Widgets/TeamStatusWidget.h"
#include "Core/HBCharacterBase.h"
#include "Core/HBHealthComponent.h"
#include "Core/HBGameState.h"
#include "UI/Widgets/BossHealthBarWidget.h"
#include "UI/Telegraph/AttackTelegraphActor.h"
#include "UI/Loading/LoadingScreenSubsystem.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"


DEFINE_LOG_CATEGORY_STATIC(LogHUDManager, Log, All);

AHUDManager::AHUDManager()
{
    PrimaryActorTick.bCanEverTick = false;
}

void AHUDManager::BeginPlay()
{
    Super::BeginPlay();

    CreateMainHUDWidget();
    StartObservingPawn();
    StartObservingRushPhase();
}

void AHUDManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    StopObservingRushPhase();
    ClearAttackTelegraphs();
    UnbindBossHealth();
    StopObservingPawn();

    if (MainHUDWidget)
    {
        MainHUDWidget->RemoveFromParent();
        MainHUDWidget = nullptr;
    }

    Super::EndPlay(EndPlayReason);
}

void AHUDManager::CreateMainHUDWidget()
{
    APlayerController* OwningPC = GetOwningPlayerController();
    if (!OwningPC || !OwningPC->IsLocalController())
    {
        return;
    }

    if (!MainHUDWidgetClass)
    {
        UE_LOG(LogHUDManager, Warning, TEXT("%s: MainHUDWidgetClass가 지정되지 않았습니다."), *GetName());
        return;
    }

    MainHUDWidget = CreateWidget<UMainHUDWidget>(OwningPC, MainHUDWidgetClass);
    if (MainHUDWidget)
    {
        MainHUDWidget->AddToViewport();
    }
}

void AHUDManager::StartObservingPawn()
{
    APlayerController* OwningPC = GetOwningPlayerController();
    if (!OwningPC || !OwningPC->IsLocalController() || !MainHUDWidget)
    {
        return;
    }

    OwningPC->OnPossessedPawnChanged.AddUniqueDynamic(this, &AHUDManager::HandlePossessedPawnChanged);

    // HUD가 폰보다 늦게 생성된 경우를 위해 현재 폰에 바로 바인딩 (없으면 이후 폰 변경 때 바인딩)
    BindHealthToPawn(OwningPC->GetPawn());
}

void AHUDManager::StopObservingPawn()
{
    if (APlayerController* OwningPC = GetOwningPlayerController())
    {
        OwningPC->OnPossessedPawnChanged.RemoveDynamic(this, &AHUDManager::HandlePossessedPawnChanged);
    }

    UnbindHealth();
}

void AHUDManager::HandlePossessedPawnChanged(APawn* InOldPawn, APawn* InNewPawn)
{
    BindHealthToPawn(InNewPawn);
}

void AHUDManager::BindHealthToPawn(APawn* InPawn)
{
    const AHBCharacterBase* Character = Cast<AHBCharacterBase>(InPawn);
    UHBHealthComponent* NewHealthComponent = Character ? Character->GetHealthComponent() : nullptr;

    if (BoundHealthComponent.Get() == NewHealthComponent)
    {
        return;
    }

    UnbindHealth();

    if (!NewHealthComponent)
    {
        return;
    }

    BoundHealthComponent = NewHealthComponent;
    NewHealthComponent->OnHealthChanged.AddUniqueDynamic(this, &AHUDManager::HandleHealthChanged);

    // 바인딩 직후 현재 값으로 한 번 채움 (다음 변경 방송 전까지 빈 값 방지)
    if (MainHUDWidget)
    {
        MainHUDWidget->UpdateHealth(NewHealthComponent->GetCurrentHP(), NewHealthComponent->GetMaxHP());
    }
}

void AHUDManager::UnbindHealth()
{
    if (UHBHealthComponent* OldHealthComponent = BoundHealthComponent.Get())
    {
        OldHealthComponent->OnHealthChanged.RemoveDynamic(this, &AHUDManager::HandleHealthChanged);
    }

    BoundHealthComponent.Reset();
}

void AHUDManager::HandleHealthChanged(float InCurrentHP, float InMaxHP)
{
    if (MainHUDWidget)
    {
        MainHUDWidget->UpdateHealth(InCurrentHP, InMaxHP);
    }
}

# pragma region Test Commands for MainHUDWidget
void AHUDManager::HUDTestHealth(float InCurrent, float InMax)
{
    if (MainHUDWidget)
    {
        MainHUDWidget->UpdateHealth(InCurrent, InMax);
    }
}

void AHUDManager::HUDTestAmmo(int32 InCurrent, int32 InReserve)
{
    if (MainHUDWidget)
    {
        MainHUDWidget->UpdateAmmo(InCurrent, InReserve);
    }
}

void AHUDManager::HUDTestReload(bool bInReloading)
{
    if (MainHUDWidget)
    {
        MainHUDWidget->SetReloading(bInReloading);
    }
}

void AHUDManager::HUDTestSpread(float InSpread)
{
    if (MainHUDWidget)
    {
        MainHUDWidget->UpdateSpread(InSpread);
    }
}

void AHUDManager::HUDTestADS(bool bInADS)
{
    if (MainHUDWidget)
    {
        MainHUDWidget->SetADS(bInADS);
    }
}

void AHUDManager::HUDTestHit(int32 InType)
{
    if (MainHUDWidget)
    {
        const int32 ClampedType = FMath::Clamp(InType, 0, 3);
        MainHUDWidget->ShowHitMarker(static_cast<EHUDHitMarkerType>(ClampedType));
    }
}

void AHUDManager::HUDTestDamage()
{
    if (MainHUDWidget)
    {
        MainHUDWidget->ShowDamageIndicator();
    }
}
#pragma endregion

UTeamStatusWidget* AHUDManager::GetTeamStatusPanel() const
{
    if (!MainHUDWidget)
    {
        return nullptr;
    }

    UTeamStatusWidget* Panel = MainHUDWidget->GetTeamStatusPanel();
    if (!Panel)
    {
        UE_LOG(LogHUDManager, Warning, TEXT("%s: 메인 HUD에 TeamStatusPanel이 없습니다."), *GetName());
    }

    return Panel;
}

#pragma region Test Commands for TeamStatusWidget
void AHUDManager::HUDTestTeamAdd(int32 InMemberId, const FString& InName)
{
    if (UTeamStatusWidget* Panel = GetTeamStatusPanel())
    {
        Panel->AddOrUpdateMember(InMemberId, FText::FromString(InName));
    }
}

void AHUDManager::HUDTestTeamRemove(int32 InMemberId)
{
    if (UTeamStatusWidget* Panel = GetTeamStatusPanel())
    {
        Panel->RemoveMember(InMemberId);
    }
}

void AHUDManager::HUDTestTeamHealth(int32 InMemberId, float InCurrent, float InMax)
{
    if (UTeamStatusWidget* Panel = GetTeamStatusPanel())
    {
        Panel->UpdateMemberHealth(InMemberId, InCurrent, InMax);
    }
}

void AHUDManager::HUDTestTeamState(int32 InMemberId, int32 InState)
{
    if (UTeamStatusWidget* Panel = GetTeamStatusPanel())
    {
        const int32 ClampedState = FMath::Clamp(InState, 0, 3);
        Panel->SetMemberState(InMemberId, static_cast<ETeamMemberHUDState>(ClampedState));
    }
}

void AHUDManager::HUDTestTeamProgress(int32 InMemberId, float InProgress)
{
    if (UTeamStatusWidget* Panel = GetTeamStatusPanel())
    {
        Panel->UpdateMemberStateProgress(InMemberId, InProgress);
    }
}

void AHUDManager::HUDTestTeamFill()
{
    UTeamStatusWidget* Panel = GetTeamStatusPanel();
    if (!Panel)
    {
        return;
    }

    const TCHAR* DummyNames[] = { TEXT("Alpha"), TEXT("Bravo"), TEXT("Charlie") };
    const int32 NameCount = UE_ARRAY_COUNT(DummyNames);
    for (int32 Index = 0; Index < NameCount; ++Index)
    {
        const int32 MemberId = Index + 1;
        Panel->AddOrUpdateMember(MemberId, FText::FromString(DummyNames[Index]));
        Panel->UpdateMemberHealth(MemberId, 100.0f, 100.0f);
        Panel->SetMemberState(MemberId, ETeamMemberHUDState::Alive);
    }
}

void AHUDManager::HUDTestTeamClear()
{
    if (UTeamStatusWidget* Panel = GetTeamStatusPanel())
    {
        Panel->ClearMembers();
    }
}
#pragma endregion

UBossHealthBarWidget* AHUDManager::GetBossHealthPanel() const
{
    if (!MainHUDWidget)
    {
        return nullptr;
    }

    UBossHealthBarWidget* Panel = MainHUDWidget->GetBossHealthPanel();
    if (!Panel)
    {
        UE_LOG(LogHUDManager, Warning, TEXT("%s: 메인 HUD에 BossHealthPanel이 없습니다."), *GetName());
    }

    return Panel;
}

void AHUDManager::StartObservingRushPhase()
{
    if (!MainHUDWidget)
    {
        return;
    }

    UWorld* World = GetWorld();
    if (AHBGameState* HBGameState = World ? World->GetGameState<AHBGameState>() : nullptr)
    {
        HBGameState->OnRushPhaseChanged.AddUniqueDynamic(this, &AHUDManager::HandleRushPhaseChanged);
    }
}

void AHUDManager::StopObservingRushPhase()
{
    UWorld* World = GetWorld();
    if (AHBGameState* HBGameState = World ? World->GetGameState<AHBGameState>() : nullptr)
    {
        HBGameState->OnRushPhaseChanged.RemoveDynamic(this, &AHUDManager::HandleRushPhaseChanged);
    }
}

void AHUDManager::HandleRushPhaseChanged(EHBRushPhase InNewPhase)
{
    // 보스 단계를 벗어나면 이전 보스 바와 남은 공격 예고를 내린다. 새 보스 바인딩은 BindBossHealth로 들어온다
    if (InNewPhase != EHBRushPhase::Boss)
    {
        ClearAttackTelegraphs();
        UnbindBossHealth();
    }
}

void AHUDManager::BindBossHealth(UHBHealthComponent* InHealthComponent, const FText& InBossName)
{
    UnbindBossHealth();

    UBossHealthBarWidget* Panel = GetBossHealthPanel();
    if (!Panel || !InHealthComponent)
    {
        return;
    }

    BoundBossHealthComponent = InHealthComponent;
    InHealthComponent->OnHealthChanged.AddUniqueDynamic(this, &AHUDManager::HandleBossHealthChanged);

    if (AActor* BossActor = InHealthComponent->GetOwner())
    {
        BossActor->OnDestroyed.AddUniqueDynamic(this, &AHUDManager::HandleBossDestroyed);
    }

    Panel->ShowBar(InBossName);
    Panel->SetHealthImmediate(InHealthComponent->GetCurrentHP(), InHealthComponent->GetMaxHP());
}

void AHUDManager::UnbindBossHealth()
{
    if (UHBHealthComponent* OldHealthComponent = BoundBossHealthComponent.Get())
    {
        OldHealthComponent->OnHealthChanged.RemoveDynamic(this, &AHUDManager::HandleBossHealthChanged);

        if (AActor* OldBossActor = OldHealthComponent->GetOwner())
        {
            OldBossActor->OnDestroyed.RemoveDynamic(this, &AHUDManager::HandleBossDestroyed);
        }
    }

    BoundBossHealthComponent.Reset();

    if (MainHUDWidget)
    {
        if (UBossHealthBarWidget* Panel = MainHUDWidget->GetBossHealthPanel())
        {
            Panel->HideBar();
        }
    }
}

void AHUDManager::HandleBossHealthChanged(float InCurrentHP, float InMaxHP)
{
    if (UBossHealthBarWidget* Panel = GetBossHealthPanel())
    {
        Panel->UpdateHealth(InCurrentHP, InMaxHP);
    }
}

void AHUDManager::HandleBossDestroyed(AActor* InDestroyedActor)
{
    ClearAttackTelegraphs();
    UnbindBossHealth();
}

void AHUDManager::SetBossPhase(int32 InPhaseNumber)
{
    if (UBossHealthBarWidget* Panel = GetBossHealthPanel())
    {
        Panel->SetPhase(InPhaseNumber);
    }
}

void AHUDManager::SetBossWeakPointExposed(bool bInExposed)
{
    if (UBossHealthBarWidget* Panel = GetBossHealthPanel())
    {
        Panel->SetWeakPointExposed(bInExposed);
    }
}

void AHUDManager::ShowAttackTelegraph(const FAttackTelegraphSpec& InSpec, const FVector& InOrigin, float InYaw, double InHitServerTime)
{
    const APlayerController* OwningPC = GetOwningPlayerController();
    UWorld* World = GetWorld();
    if (!World || !OwningPC || !OwningPC->IsLocalController())
    {
        return;
    }

    if (!AttackTelegraphClass)
    {
        UE_LOG(LogHUDManager, Warning, TEXT("%s: AttackTelegraphClass가 지정되지 않았습니다."), *GetName());
        return;
    }

    ActiveTelegraphs.RemoveAll([](const TWeakObjectPtr<AAttackTelegraphActor>& InTelegraph)
    {
        return !InTelegraph.IsValid();
    });

    FActorSpawnParameters SpawnParams;
    SpawnParams.Owner = this;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    if (AAttackTelegraphActor* Telegraph = World->SpawnActor<AAttackTelegraphActor>(AttackTelegraphClass, InOrigin, FRotator::ZeroRotator, SpawnParams))
    {
        ActiveTelegraphs.Add(Telegraph);
        Telegraph->StartTelegraph(InSpec, InOrigin, InYaw, InHitServerTime);
    }
}

void AHUDManager::ClearAttackTelegraphs()
{
    for (const TWeakObjectPtr<AAttackTelegraphActor>& Telegraph : ActiveTelegraphs)
    {
        if (Telegraph.IsValid())
        {
            Telegraph->Destroy();
        }
    }

    ActiveTelegraphs.Reset();
}

#pragma region Test Commands for BossHealthBarWidget
void AHUDManager::HUDTestBossShow(const FString& InName)
{
    UnbindBossHealth();

    if (UBossHealthBarWidget* Panel = GetBossHealthPanel())
    {
        Panel->ShowBar(FText::FromString(InName));
        Panel->SetHealthImmediate(1000.0f, 1000.0f);
        Panel->SetPhase(1);
    }
}

void AHUDManager::HUDTestBossHide()
{
    UnbindBossHealth();
}

void AHUDManager::HUDTestBossHealth(float InCurrent, float InMax)
{
    if (UBossHealthBarWidget* Panel = GetBossHealthPanel())
    {
        Panel->UpdateHealth(InCurrent, InMax);
    }
}

void AHUDManager::HUDTestBossPhase(int32 InPhaseNumber)
{
    SetBossPhase(InPhaseNumber);
}

void AHUDManager::HUDTestBossWeakPoint(bool bInExposed)
{
    SetBossWeakPointExposed(bInExposed);
}

void AHUDManager::HUDTestBossBindNearest()
{
    UWorld* World = GetWorld();
    const APlayerController* OwningPC = GetOwningPlayerController();
    const APawn* OwnPawn = OwningPC ? OwningPC->GetPawn() : nullptr;
    if (!World || !OwnPawn)
    {
        return;
    }

    AHBCharacterBase* Nearest = nullptr;
    float NearestDistSq = TNumericLimits<float>::Max();
    for (TActorIterator<AHBCharacterBase> It(World); It; ++It)
    {
        AHBCharacterBase* Candidate = *It;
        if (Candidate == OwnPawn || !Candidate->GetHealthComponent())
        {
            continue;
        }

        const float DistSq = FVector::DistSquared(Candidate->GetActorLocation(), OwnPawn->GetActorLocation());
        if (DistSq < NearestDistSq)
        {
            NearestDistSq = DistSq;
            Nearest = Candidate;
        }
    }

    if (!Nearest)
    {
        UE_LOG(LogHUDManager, Warning, TEXT("%s: 바인딩할 AHBCharacterBase가 레벨에 없습니다."), *GetName());
        return;
    }

    BindBossHealth(Nearest->GetHealthComponent(), FText::FromString(Nearest->GetName()));
}
#pragma endregion

#pragma region Test Commands for AttackTelegraph
void AHUDManager::ShowTestTelegraph(FAttackTelegraphSpec InSpec, float InForward, float InRight)
{
    const APlayerController* OwningPC = GetOwningPlayerController();
    const APawn* OwnPawn = OwningPC ? OwningPC->GetPawn() : nullptr;
    if (!OwnPawn)
    {
        return;
    }

    InSpec.LocalOffset = FVector2D(InForward, InRight);
    ShowAttackTelegraph(InSpec, OwnPawn->GetActorLocation(), OwningPC->GetControlRotation().Yaw);
}

void AHUDManager::HUDTestTelegraphCircle(float InRadius, float InDuration, float InForward, float InRight)
{
    ShowTestTelegraph(FAttackTelegraphSpec::MakeCircle(InRadius, InDuration), InForward, InRight);
}

void AHUDManager::HUDTestTelegraphCone(float InOuterRadius, float InInnerRadius, float InConeAngle, float InDuration, float InForward, float InRight)
{
    ShowTestTelegraph(FAttackTelegraphSpec::MakeCone(InOuterRadius, InInnerRadius, InConeAngle, InDuration), InForward, InRight);
}

void AHUDManager::HUDTestTelegraphRect(float InWidth, float InLength, float InDuration, float InForward, float InRight)
{
    ShowTestTelegraph(FAttackTelegraphSpec::MakeRectangle(InWidth, InLength, InDuration), InForward, InRight);
}

void AHUDManager::HUDTestTelegraphClear()
{
    ClearAttackTelegraphs();
}
#pragma endregion

#pragma region Test Commands for LoadingScreen
void AHUDManager::HUDTestLoading(float InSeconds, FName InMapName)
{
    const UGameInstance* GameInstance = GetGameInstance();
    if (ULoadingScreenSubsystem* LoadingScreen = GameInstance ? GameInstance->GetSubsystem<ULoadingScreenSubsystem>() : nullptr)
    {
        LoadingScreen->PreviewLoadingScreen(InMapName, InSeconds);
    }
}
#pragma endregion
