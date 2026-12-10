// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/HUD/HUDManager.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/PlayerController.h"
#include "UI/Widgets/MainHUDWidget.h"
#include "UI/Widgets/TeamStatusWidget.h"


DEFINE_LOG_CATEGORY_STATIC(LogHUDManager, Log, All);

AHUDManager::AHUDManager()
{
    PrimaryActorTick.bCanEverTick = false;
}

void AHUDManager::BeginPlay()
{
    Super::BeginPlay();

    CreateMainHUDWidget();
}

void AHUDManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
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
