#include "Loot/HBRewardChest.h"
#include "Loot/HBLootDebugNotice.h"
#include "Components/StaticMeshComponent.h"
#include "Core/HBPlayerState.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Loot/HBLootFunctionLibrary.h"
#include "Net/UnrealNetwork.h"

AHBRewardChest::AHBRewardChest()
{
    PrimaryActorTick.bCanEverTick = false;
    bReplicates = true;

    ChestMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ChestMesh"));
    SetRootComponent(ChestMesh);
}

void AHBRewardChest::GetLifetimeReplicatedProps(
    TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AHBRewardChest, ClaimedPlayers);
    DOREPLIFETIME(AHBRewardChest, bRetired);
}

void AHBRewardChest::RetireChest()
{
    if (!HasAuthority() || bRetired) return;
    bRetired = true;
    OnRep_Retired();
    ForceNetUpdate();
}

void AHBRewardChest::OnRep_Retired()
{
    // 메시만 숨기고 액터는 남겨 PendingRewards를 유지한다.
    ChestMesh->SetHiddenInGame(bRetired, true);
    if (bRetired) SetActorEnableCollision(false);
}

bool AHBRewardChest::CanInteract(const APawn* Interactor) const
{
    if (bRetired || !IsValid(Interactor) || !IsValid(DropTable.Get()) || RollCount <= 0)
    {
        return false;
    }

    // 캐릭터가 다시 생성되어도 같은 플레이어의 수령 기록을 유지한다.
    AHBPlayerState* PS = Interactor->GetPlayerState<AHBPlayerState>();
    return IsValid(PS) && PS->GetLifeState() == EHBPlayerLifeState::Alive
        && !ClaimedPlayers.Contains(PS);
}

void AHBRewardChest::Interact(APawn* Interactor)
{
    // Core의 Server_Interact가 요청자의 폰과 상자 사이의 거리를 확인한다.
    if (!HasAuthority() || !GetWorld() || GetWorld()->GetNetMode() == NM_Client
        || !CanInteract(Interactor))
    {
        return;
    }

    APlayerController* PC = Cast<APlayerController>(Interactor->GetController());
    if (!IsValid(PC) || PC->GetPawn() != Interactor)
    {
        return;
    }

    APlayerState* PS = Interactor->GetPlayerState();
    TArray<FHBItemStack> Rewards =
        UHBLootFunctionLibrary::RollLoot(this, DropTable.Get(), RollCount);

    // 잘못된 테이블 등으로 추첨에 실패하면 다시 시도할 수 있게 한다.
    if (Rewards.Num() != RollCount)
    {
        UE_LOG(LogTemp, Warning, TEXT("RewardChest: Roll failed"));
        return;
    }

    ClaimedPlayers.Add(PS);
    PendingRewards.Add(TWeakObjectPtr<APlayerState>(PS), MoveTemp(Rewards));
    ForceNetUpdate();

#if !UE_BUILD_SHIPPING
    // 서버 로그에서 플레이어별로 성공 횟수만 확인한다.
    UE_LOG(LogTemp, Log, TEXT("RewardChest: PlayerId=%d Rolls=%d"),
        PS->GetPlayerId(), RollCount);
    // 이미 추첨한 결과를 표시한다. 추가로 추첨하지 않는다.
    FString Summary = FString::Printf(TEXT("RewardChest  PlayerId=%d"), PS->GetPlayerId());
    for (const FHBItemStack& Item : PendingRewards.FindChecked(TWeakObjectPtr<APlayerState>(PS)))
    {
        Summary += FString::Printf(TEXT("\n%s  x%d"), *Item.ItemId.ToString(), Item.Count);
    }

    // 공유 상자의 소유권은 유지하고 안내 액터만 요청자의 소유로 만든다.
    FActorSpawnParameters Params;
    Params.Owner = PC;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    AHBLootDebugNotice* Notice = GetWorld()->SpawnActor<AHBLootDebugNotice>(
        AHBLootDebugNotice::StaticClass(), GetActorTransform(), Params);
    if (Notice)
    {
        Notice->InitializeNotice(Summary);
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("RewardChest: Failed to spawn debug notice"));
    }
#endif
}

FText AHBRewardChest::GetInteractionText(const APawn* Interactor) const
{
    return CanInteract(Interactor)
        ? NSLOCTEXT("HBLoot", "OpenRewardChest", "보상 상자 열기")
        : FText::GetEmpty();
}
