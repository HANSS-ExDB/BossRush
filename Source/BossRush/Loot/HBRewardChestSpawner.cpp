#include "Loot/HBRewardChestSpawner.h"
#include "Components/SceneComponent.h"
#include "Core/HBGameState.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Loot/HBRewardChest.h"

AHBRewardChestSpawner::AHBRewardChestSpawner()
{
    PrimaryActorTick.bCanEverTick = false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("SpawnPoint")));
}

void AHBRewardChestSpawner::BeginPlay()
{
    Super::BeginPlay();
    // 맵 배치형 비복제 액터는 클라이언트에서도 HasAuthority가 참일 수 있다.
    if (GetNetMode() == NM_Client || !HasAuthority()) return;

    AHBGameState* State = GetWorld()->GetGameState<AHBGameState>();
    if (!State || !RewardChestClass)
    {
        UE_LOG(LogTemp, Warning, TEXT("LootSpawner: Check HBGameState and RewardChestClass"));
        return;
    }

    // 같은 월드에 실수로 두 개를 배치해도 먼저 등록한 하나만 작동한다.
    for (TActorIterator<AHBRewardChestSpawner> It(GetWorld()); It; ++It)
    {
        if (*It != this && It->RushState.IsValid())
        {
            UE_LOG(LogTemp, Warning, TEXT("LootSpawner: Duplicate ignored: %s"), *GetName());
            return;
        }
    }

    RushState = State;
    PreviousPhase = State->GetRushPhase();
    State->OnRushPhaseChanged.AddUniqueDynamic(this, &AHBRewardChestSpawner::HandleRushPhaseChanged);
    UE_LOG(LogTemp, Log, TEXT("LootSpawner: Ready"));
}

void AHBRewardChestSpawner::HandleRushPhaseChanged(EHBRushPhase NewPhase)
{
    AHBGameState* State = RushState.Get();
    if (!State || GetNetMode() == NM_Client || !HasAuthority()) return;

    const EHBRushPhase OldPhase = PreviousPhase;
    PreviousPhase = NewPhase;

    // 이전 상자는 숨겨도 서버의 임시 보상은 이번 러시 동안 유지한다.
    if (NewPhase == EHBRushPhase::Boss || NewPhase == EHBRushPhase::Hub ||
        NewPhase == EHBRushPhase::Ready)
    {
        if (ActiveChest.IsValid()) ActiveChest->RetireChest();
        ActiveChest.Reset();
        // 새 출격에서는 지난 러시의 테스트용 상자를 정리한다.
        if (NewPhase == EHBRushPhase::Boss && State->GetRushId() != LastRushId)
        {
            for (const auto& Chest : SpawnedChests)
            {
                if (Chest.IsValid()) Chest->Destroy();
            }
            SpawnedChests.Reset();
        }
        return;
    }

    // 전멸로 진입한 Result에서는 보상을 생성하지 않는다.
    if (OldPhase != EHBRushPhase::Boss) return;
    if (NewPhase != EHBRushPhase::Maintenance &&
        !(NewPhase == EHBRushPhase::Result && State->IsRushCleared())) return;

    const FGuid RushId = State->GetRushId();
    const int32 BossIndex = State->GetCurrentBossIndex();
    if (!RushId.IsValid() || BossIndex < 0 ||
        (RushId == LastRushId && BossIndex == LastBossIndex)) return;

    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride =
        ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
    AHBRewardChest* Chest = GetWorld()->SpawnActor<AHBRewardChest>(
        RewardChestClass.Get(), GetActorLocation(), GetActorRotation(), Params);
    if (!IsValid(Chest))
    {
        UE_LOG(LogTemp, Warning, TEXT("LootSpawner: Spawn failed"));
        return;
    }

    ActiveChest = Chest;
    SpawnedChests.Emplace(Chest);
    LastRushId = RushId;
    LastBossIndex = BossIndex;
    UE_LOG(LogTemp, Log, TEXT("LootSpawner: Spawned BossIndex=%d Chest=%s"),
        BossIndex, *Chest->GetName());
}

void AHBRewardChestSpawner::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (RushState.IsValid())
    {
        RushState->OnRushPhaseChanged.RemoveDynamic(this, &AHBRewardChestSpawner::HandleRushPhaseChanged);
        RushState.Reset();
    }
    Super::EndPlay(EndPlayReason);
}
