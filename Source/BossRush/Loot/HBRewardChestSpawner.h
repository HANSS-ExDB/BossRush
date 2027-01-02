#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Types/HBRushTypes.h"
#include "HBRewardChestSpawner.generated.h"

class AHBGameState;
class AHBRewardChest;

// 아레나에 한 개 배치한다. 서버에서만 러시 단계 변경을 구독한다.
UCLASS()
class BOSSRUSH_API AHBRewardChestSpawner : public AActor
{
    GENERATED_BODY()

public:
    AHBRewardChestSpawner();

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    // 드롭 테이블과 추첨 횟수가 설정된 BP_RewardChest를 선택한다.
    UPROPERTY(EditAnywhere, Category = "Loot")
    TSubclassOf<AHBRewardChest> RewardChestClass;

    UFUNCTION()
    void HandleRushPhaseChanged(EHBRushPhase NewPhase);

    TWeakObjectPtr<AHBGameState> RushState;
    TWeakObjectPtr<AHBRewardChest> ActiveChest;
    TArray<TWeakObjectPtr<AHBRewardChest>> SpawnedChests;
    EHBRushPhase PreviousPhase = EHBRushPhase::Hub;
    FGuid LastRushId;
    int32 LastBossIndex = INDEX_NONE;
};
