// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/HUD/HUDManager.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/PlayerController.h"
#include "UI/Widgets/MainHUDWidget.h"
#include "UI/Widgets/HUDRootWidget.h"
#include "UI/Widgets/HBScreenWidget.h"
#include "UI/Widgets/ResultScreenWidget.h"
#include "UI/Widgets/TeamStatusWidget.h"
#include "Core/HBCharacterBase.h"
#include "Core/HBHealthComponent.h"
#include "Core/HBGameState.h"
#include "Combat/HBWeaponActor.h"
#include "Combat/HBWeaponComponent.h"
#include "Player/HBPlayerCharacter.h"
#include "Interfaces/HBInteractable.h"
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

    // TEMP(Draft): 실제 보상이 연결되기 전까지 쓰는 예시 (아이콘은 StylizedFPSUI 키트)
    auto AddPreviewReward = [this](FName InItemId, const FText& InName, EHBItemType InType, EHBItemRarity InRarity, int32 InCount, const TCHAR* InIconPath)
    {
        FItemSlotViewData& Item = PreviewRewards.AddDefaulted_GetRef();
        Item.ItemId = InItemId;
        Item.ItemName = InName;
        Item.ItemType = InType;
        Item.Rarity = InRarity;
        Item.Count = InCount;
        Item.Icon = TSoftObjectPtr<UTexture2D>(FSoftObjectPath(FString(TEXT("/Game/External/UI/StylizedFPSUI_Lite/Textures/Icons/Flat/")) + InIconPath));
    };
    AddPreviewReward(TEXT("Preview_Shotgun"), NSLOCTEXT("HBResult", "PreviewShotgun", "산탄총"), EHBItemType::Weapon, EHBItemRarity::Rare, 1, TEXT("HUD_Weapons/T_Icon_HudWeapons_Shotgun.T_Icon_HudWeapons_Shotgun"));
    AddPreviewReward(TEXT("Preview_Material"), NSLOCTEXT("HBResult", "PreviewMaterial", "강화 재료"), EHBItemType::Material, EHBItemRarity::Common, 12, TEXT("System/T_Icon_Sys_Repair.T_Icon_Sys_Repair"));
    AddPreviewReward(TEXT("Preview_BossMaterial"), NSLOCTEXT("HBResult", "PreviewBossMaterial", "보스 재료"), EHBItemType::BossMaterial, EHBItemRarity::Rare, 3, TEXT("System/T_Icon_Sys_Settings.T_Icon_Sys_Settings"));
    AddPreviewReward(TEXT("Preview_Mod"), NSLOCTEXT("HBResult", "PreviewMod", "이동 모드"), EHBItemType::Mod, EHBItemRarity::Epic, 1, TEXT("Skills/T_Icon_Skill_Dash.T_Icon_Skill_Dash"));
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

    if (HUDRootWidget)
    {
        // 화면이 열린 채 맵을 옮기면 입력이 막힌 상태가 다음 맵까지 남으므로 먼저 닫는다
        HUDRootWidget->CloseScreen();
        HUDRootWidget->OnOpenScreenChanged.RemoveAll(this);
        HUDRootWidget->RemoveFromParent();
        HUDRootWidget = nullptr;
        MainHUDWidget = nullptr;
    }
    else if (MainHUDWidget)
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

    if (HUDRootWidgetClass)
    {
        HUDRootWidget = CreateWidget<UHUDRootWidget>(OwningPC, HUDRootWidgetClass);
        if (HUDRootWidget)
        {
            HUDRootWidget->OnOpenScreenChanged.AddUObject(this, &AHUDManager::HandleOpenScreenChanged);
            HUDRootWidget->AddToViewport();
            MainHUDWidget = HUDRootWidget->GetCombatLayer();
        }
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
    BindInteractToPawn(InPawn);
}

void AHUDManager::UnbindFromPawn()
{
    UnbindHealth();
    UnbindWeapon();
    UnbindAim();
    UnbindInteract();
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

void AHUDManager::BindInteractToPawn(APawn* InPawn)
{
    AHBPlayerCharacter* NewCharacter = Cast<AHBPlayerCharacter>(InPawn);

    // 이전 캐릭터가 이미 파괴됐으면 약한 참조가 nullptr이라, 새 폰이 있을 때만 같은 대상인지 비교한다
    if (NewCharacter && BoundInteractCharacter.Get() == NewCharacter)
    {
        return;
    }

    UnbindInteract();

    if (!NewCharacter)
    {
        return;
    }

    BoundInteractCharacter = NewCharacter;
    NewCharacter->OnInteractTargetChanged.AddUniqueDynamic(this, &AHUDManager::HandleInteractTargetChanged);

    // 이미 잡힌 대상은 다시 방송되지 않으므로 바인딩 직후 한 번 읽는다
    HandleInteractTargetChanged(NewCharacter->GetInteractTarget());
}

void AHUDManager::UnbindInteract()
{
    if (AHBPlayerCharacter* OldCharacter = BoundInteractCharacter.Get())
    {
        OldCharacter->OnInteractTargetChanged.RemoveDynamic(this, &AHUDManager::HandleInteractTargetChanged);
    }

    BoundInteractCharacter.Reset();

    if (MainHUDWidget)
    {
        MainHUDWidget->HideInteractPrompt();
    }
}

void AHUDManager::HandleInteractTargetChanged(AActor* InNewTarget)
{
    if (!MainHUDWidget)
    {
        return;
    }

    const AHBPlayerCharacter* Character = BoundInteractCharacter.Get();
    const IHBInteractable* Interactable = Cast<IHBInteractable>(InNewTarget);
    if (!Character || !Interactable)
    {
        MainHUDWidget->HideInteractPrompt();
        return;
    }

    // 키는 바뀔 수 있어 문구를 띄울 때마다 읽는다. 조종을 시작한 직후에는 빈 키일 수 있다
    const FKey InteractKey = Character->GetInteractKey();
    const FText KeyText = InteractKey.IsValid() ? InteractKey.GetDisplayName() : FText::GetEmpty();
    MainHUDWidget->ShowInteractPrompt(KeyText, Interactable->GetInteractionText(Character));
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

void AHUDManager::HUDTestInteract(const FString& InKey, const FString& InText)
{
    if (MainHUDWidget)
    {
        MainHUDWidget->ShowInteractPrompt(FText::FromString(InKey), FText::FromString(InText));
    }
}

void AHUDManager::HUDTestInteractHide()
{
    if (MainHUDWidget)
    {
        MainHUDWidget->HideInteractPrompt();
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
        OldGameState->OnRushPhaseChanged.RemoveDynamic(this, &AHUDManager::HandleRushPhaseChanged);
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
    InGameState->OnRushPhaseChanged.AddUniqueDynamic(this, &AHUDManager::HandleRushPhaseChanged);

    // 이미 싸우는 중에 HUD가 생긴 경우(늦게 들어온 클라이언트 등)를 위해 현재 보스로 한 번 맞춘다
    HandleCurrentBossChanged(InGameState->GetCurrentBoss());
    HandleRushPhaseChanged(InGameState->GetRushPhase());
}

void AHUDManager::HandleRushPhaseChanged(EHBRushPhase InNewPhase)
{
    const AHBGameState* HBGameState = BoundGameState.Get();
    if (!HBGameState)
    {
        return;
    }

    if (InNewPhase == EHBRushPhase::Result)
    {
        const bool bCleared = HBGameState->IsRushCleared();
        const float ElapsedSeconds = RushStartServerTime >= 0.0f
            ? FMath::Max(static_cast<float>(HBGameState->GetServerWorldTimeSeconds()) - RushStartServerTime, 0.0f)
            : -1.0f;
        // 실패하면 현재 보스는 아직 못 잡은 보스다
        const int32 DefeatedBossCount = HBGameState->GetCurrentBossIndex() + (bCleared ? 1 : 0);
        ShowResultScreen(bCleared, ElapsedSeconds, DefeatedBossCount);
        return;
    }

    CloseResultScreen();

    if (InNewPhase == EHBRushPhase::Hub || InNewPhase == EHBRushPhase::Ready)
    {
        RushStartServerTime = -1.0f;
    }
    else if (InNewPhase == EHBRushPhase::Boss && HBGameState->GetCurrentBossIndex() == 0)
    {
        RushStartServerTime = static_cast<float>(HBGameState->GetServerWorldTimeSeconds());
    }
}

void AHUDManager::ShowResultScreen(bool bInCleared, float InElapsedSeconds, int32 InDefeatedBossCount)
{
    UResultScreenWidget* ResultScreen = HUDRootWidget ? HUDRootWidget->GetResultScreen() : nullptr;
    if (!ResultScreen)
    {
        UE_LOG(LogHUDManager, Warning, TEXT("%s: 결과 화면을 열 수 없습니다. HUDRootWidgetClass(WBP_HUDRoot)와 그 안의 ResultScreen을 확인하세요."), *GetName());
        return;
    }

    FRushResultViewData Result;
    Result.bCleared = bInCleared;
    Result.ElapsedSeconds = InElapsedSeconds;
    Result.DefeatedBossCount = InDefeatedBossCount;

    // TEMP(Draft): 실패하면 재료만 가져가는 규칙을 예시 보상에도 맞춘다
    TArray<FItemSlotViewData> Rewards = PreviewRewards;
    if (!bInCleared)
    {
        Rewards.RemoveAll([](const FItemSlotViewData& Item)
        {
            return Item.ItemType != EHBItemType::Material && Item.ItemType != EHBItemType::BossMaterial;
        });
    }

    ResultScreen->SetResult(Result, Rewards);
    HUDRootWidget->OpenScreen(ResultScreen);
    UE_LOG(LogHUDManager, Log, TEXT("결과 화면: %s, %.1f초, 처치한 보스 %d"), bInCleared ? TEXT("성공") : TEXT("실패"), InElapsedSeconds, InDefeatedBossCount);
}

void AHUDManager::CloseResultScreen()
{
    if (HUDRootWidget && HUDRootWidget->GetOpenScreen() && HUDRootWidget->GetOpenScreen() == HUDRootWidget->GetResultScreen())
    {
        HUDRootWidget->CloseScreen();
    }
}

void AHUDManager::HandleOpenScreenChanged(UHBScreenWidget* InScreen)
{
    APlayerController* OwningPC = GetOwningPlayerController();
    if (!OwningPC)
    {
        return;
    }

    const bool bShowCursor = InScreen && InScreen->WantsMouseCursor();
    if (bShowCursor)
    {
        // 누르고 있던 이동·사격 키가 눌린 채로 남지 않게 한다
        OwningPC->FlushPressedKeys();
        OwningPC->SetInputMode(FInputModeUIOnly());
    }
    else
    {
        OwningPC->SetInputMode(FInputModeGameOnly());
    }
    OwningPC->SetShowMouseCursor(bShowCursor);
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

#pragma region Test Commands for ResultScreen
void AHUDManager::HUDTestResult(bool bInCleared, float InSeconds, int32 InBossCount)
{
    ShowResultScreen(bInCleared, InSeconds, InBossCount);
}

void AHUDManager::HUDTestResultClose()
{
    CloseResultScreen();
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
