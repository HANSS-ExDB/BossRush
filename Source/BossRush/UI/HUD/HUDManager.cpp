// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/HUD/HUDManager.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/PlayerController.h"
#include "UI/Widgets/MainHUDWidget.h"
#include "UI/Widgets/TeamStatusWidget.h"
#include "Core/HBCharacterBase.h"
#include "Core/HBHealthComponent.h"
#include "Core/HBGameState.h"
#include "Combat/HBWeaponActor.h"
#include "Combat/HBWeaponComponent.h"
#include "Player/HBPlayerCharacter.h"
#include "UI/Widgets/BossHealthBarWidget.h"
#include "Boss/HBBossCharacter.h"
#include "Boss/HBBossDataAsset.h"
#include "Types/HBGameplayTags.h"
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
    StartObservingGameState();
}

void AHUDManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    StopObservingGameState();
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
    BindToPawn(OwningPC->GetPawn());
}

void AHUDManager::StopObservingPawn()
{
    if (APlayerController* OwningPC = GetOwningPlayerController())
    {
        OwningPC->OnPossessedPawnChanged.RemoveDynamic(this, &AHUDManager::HandlePossessedPawnChanged);
    }

    UnbindFromPawn();
}

void AHUDManager::HandlePossessedPawnChanged(APawn* InOldPawn, APawn* InNewPawn)
{
    BindToPawn(InNewPawn);
}

void AHUDManager::BindToPawn(APawn* InPawn)
{
    BindHealthToPawn(InPawn);
    BindWeaponToPawn(InPawn);
    BindAimToPawn(InPawn);
}

void AHUDManager::UnbindFromPawn()
{
    UnbindHealth();
    UnbindWeapon();
    UnbindAim();
}

void AHUDManager::BindWeaponToPawn(APawn* InPawn)
{
    UHBWeaponComponent* NewWeaponComponent = InPawn ? InPawn->FindComponentByClass<UHBWeaponComponent>() : nullptr;

    if (BoundWeaponComponent.Get() == NewWeaponComponent)
    {
        return;
    }

    UnbindWeapon();

    if (!NewWeaponComponent)
    {
        return;
    }

    BoundWeaponComponent = NewWeaponComponent;
    NewWeaponComponent->OnAmmoChanged.AddUniqueDynamic(this, &AHUDManager::HandleAmmoChanged);

    // 바인딩 직후 현재 탄약으로 한 번 채움. 무기가 아직 복제되지 않았으면 0으로 두고,
    // 무기가 장착되면 무기 컴포넌트가 OnAmmoChanged로 다시 알린다
    if (MainHUDWidget)
    {
        const AHBWeaponActor* EquippedWeapon = NewWeaponComponent->GetEquippedWeapon();
        MainHUDWidget->UpdateAmmo(
            EquippedWeapon ? EquippedWeapon->GetCurrentAmmo() : 0,
            EquippedWeapon ? EquippedWeapon->GetReserveAmmo() : 0);
    }
}

void AHUDManager::UnbindWeapon()
{
    if (UHBWeaponComponent* OldWeaponComponent = BoundWeaponComponent.Get())
    {
        OldWeaponComponent->OnAmmoChanged.RemoveDynamic(this, &AHUDManager::HandleAmmoChanged);
    }

    BoundWeaponComponent.Reset();
}

void AHUDManager::HandleAmmoChanged(int32 InCurrentAmmo, int32 InReserveAmmo)
{
    if (MainHUDWidget)
    {
        MainHUDWidget->UpdateAmmo(InCurrentAmmo, InReserveAmmo);
    }
}

void AHUDManager::BindAimToPawn(APawn* InPawn)
{
    AHBPlayerCharacter* NewCharacter = Cast<AHBPlayerCharacter>(InPawn);

    if (BoundAimCharacter.Get() == NewCharacter)
    {
        return;
    }

    UnbindAim();

    if (!NewCharacter)
    {
        // 조준 정보를 주지 않는 폰이면 크로스헤어를 기본(비조준) 상태로 둔다
        if (MainHUDWidget)
        {
            MainHUDWidget->SetADS(false);
        }
        return;
    }

    BoundAimCharacter = NewCharacter;
    NewCharacter->OnAimStateChanged.AddUniqueDynamic(this, &AHUDManager::HandleAimStateChanged);

    // 바인딩 직후 현재 조준 상태로 한 번 맞춤
    if (MainHUDWidget)
    {
        MainHUDWidget->SetADS(NewCharacter->IsAiming());
    }
}

void AHUDManager::UnbindAim()
{
    if (AHBPlayerCharacter* OldCharacter = BoundAimCharacter.Get())
    {
        OldCharacter->OnAimStateChanged.RemoveDynamic(this, &AHUDManager::HandleAimStateChanged);
    }

    BoundAimCharacter.Reset();
}

void AHUDManager::HandleAimStateChanged(bool bInIsAiming)
{
    if (MainHUDWidget)
    {
        MainHUDWidget->SetADS(bInIsAiming);
    }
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

void AHUDManager::StartObservingGameState()
{
    UWorld* World = GetWorld();
    if (!World || !MainHUDWidget)
    {
        return;
    }

    if (AGameStateBase* GameState = World->GetGameState())
    {
        HandleGameStateSet(GameState);
        return;
    }

    // 클라이언트에서 HUD가 GameState보다 먼저 생긴 경우: GameState가 설정될 때 바인딩
    GameStateSetHandle = World->GameStateSetEvent.AddUObject(this, &AHUDManager::HandleGameStateSet);
}

void AHUDManager::StopObservingGameState()
{
    if (UWorld* World = GetWorld())
    {
        World->GameStateSetEvent.Remove(GameStateSetHandle);
    }
    GameStateSetHandle.Reset();

    if (AHBGameState* OldGameState = BoundGameState.Get())
    {
        OldGameState->OnCurrentBossChanged.RemoveDynamic(this, &AHUDManager::HandleCurrentBossChanged);
    }
    BoundGameState.Reset();
}

void AHUDManager::HandleGameStateSet(AGameStateBase* InGameState)
{
    if (UWorld* World = GetWorld())
    {
        World->GameStateSetEvent.Remove(GameStateSetHandle);
    }
    GameStateSetHandle.Reset();

    BindToGameState(Cast<AHBGameState>(InGameState));
}

void AHUDManager::BindToGameState(AHBGameState* InGameState)
{
    if (!InGameState || BoundGameState.Get() == InGameState)
    {
        return;
    }

    BoundGameState = InGameState;
    InGameState->OnCurrentBossChanged.AddUniqueDynamic(this, &AHUDManager::HandleCurrentBossChanged);

    // 이미 싸우는 중에 HUD가 생긴 경우(늦게 들어온 클라이언트 등)를 위해 현재 보스로 한 번 맞춘다
    HandleCurrentBossChanged(InGameState->GetCurrentBoss());
}

void AHUDManager::HandleCurrentBossChanged(AHBBossCharacter* InNewBoss)
{
    UHBHealthComponent* NewHealthComponent = InNewBoss ? InNewBoss->GetHealthComponent() : nullptr;
    if (!NewHealthComponent)
    {
        // 보스 처치·러시 종료, 또는 클라이언트에 보스 액터가 아직 안 옴 (도착하면 다시 불린다)
        UnbindBossHealth();
        return;
    }

    if (BoundBossHealthComponent.Get() == NewHealthComponent)
    {
        return;
    }

    BindBossHealth(NewHealthComponent, GetBossDisplayName(InNewBoss));
    BindBossWeakPoint(InNewBoss);
}

void AHUDManager::BindBossWeakPoint(AHBBossCharacter* InBoss)
{
    UnbindBossWeakPoint();

    if (!InBoss)
    {
        return;
    }

    BoundWeakPointBoss = InBoss;
    InBoss->OnWeakPointExposedChanged.AddUniqueDynamic(this, &AHUDManager::HandleBossWeakPointExposedChanged);

    // 이미 약점이 열린 상태에서 바인딩된 경우를 위해 현재 태그로 맞춘다
    SetBossWeakPointExposed(InBoss->HasStateTag(HBGameplayTags::State_Boss_WeakPointExposed));
}

void AHUDManager::UnbindBossWeakPoint()
{
    if (AHBBossCharacter* OldBoss = BoundWeakPointBoss.Get())
    {
        OldBoss->OnWeakPointExposedChanged.RemoveDynamic(this, &AHUDManager::HandleBossWeakPointExposedChanged);
    }

    BoundWeakPointBoss.Reset();
}

void AHUDManager::HandleBossWeakPointExposedChanged(bool bInExposed)
{
    SetBossWeakPointExposed(bInExposed);
}

FText AHUDManager::GetBossDisplayName(const AHBBossCharacter* InBoss)
{
    if (!InBoss)
    {
        return FText::GetEmpty();
    }

    const UHBBossDataAsset* BossData = InBoss->GetBossData();
    if (BossData && !BossData->DisplayName.IsEmpty())
    {
        return BossData->DisplayName;
    }

    return FText::FromString(InBoss->GetName());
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
    UnbindBossWeakPoint();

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
