#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interfaces/HBInteractable.h"
#include "Types/HBItemTypes.h"
#include "HBRewardChest.generated.h"

class APlayerState;
class UDataTable;
class UStaticMeshComponent;

// 맵에 하나 배치해 여러 플레이어가 사용할 수 있는 테스트 보상 상자
UCLASS()
class BOSSRUSH_API AHBRewardChest : public AActor, public IHBInteractable
{
    GENERATED_BODY()

public:
    AHBRewardChest();

    virtual bool CanInteract(const APawn* Interactor) const override;
    virtual void Interact(APawn* Interactor) override;
    virtual FText GetInteractionText(const APawn* Interactor) const override;

    // 다음 전투가 시작되면 새 상호작용과 충돌을 차단한다.
    void RetireChest();

private:
    UPROPERTY(ReplicatedUsing = OnRep_Retired)
    bool bRetired = false;

    UFUNCTION()
    void OnRep_Retired();

    // BP에서 임시 큐브 또는 실제 상자 메시를 지정한다.
    UPROPERTY(VisibleAnywhere, Category = "Chest")
    TObjectPtr<UStaticMeshComponent> ChestMesh;

    // 보스 데이터 연동 전에는 테스트 상자에서 직접 설정한다.
    UPROPERTY(EditDefaultsOnly, Category = "Chest|Loot")
    TObjectPtr<UDataTable> DropTable = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "Chest|Loot", meta = (ClampMin = "1"))
    int32 RollCount = 3;

    // 수령 여부만 동기화해 이미 연 사람의 상호작용 안내를 끈다.
    UPROPERTY(Replicated)
    TArray<TObjectPtr<APlayerState>> ClaimedPlayers;

    // 추첨 결과는 서버에서 상자가 유지되는 동안만 보관한다.
    // 이후 인벤토리 연동 시 실제 지급 성공을 기준으로 수령을 확정한다.
    TMap<TWeakObjectPtr<APlayerState>, TArray<FHBItemStack>> PendingRewards;

    virtual void GetLifetimeReplicatedProps(
        TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};
