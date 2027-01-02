#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HBLootDebugNotice.generated.h"

class SWidget;
class UGameViewportClient;

// 개발 테스트 전용. 상자와 별개로 각 플레이어에게 자기 추첨 결과만 전달한다.
UCLASS(NotBlueprintable, Transient)
class BOSSRUSH_API AHBLootDebugNotice : public AActor
{
    GENERATED_BODY()

public:
    AHBLootDebugNotice();

    // 서버에서 생성 직후 설정한다. 리슨 서버의 로컬 플레이어도 직접 처리한다.
    void InitializeNotice(const FString& InMessage);

    virtual void GetLifetimeReplicatedProps(
        TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    UPROPERTY(ReplicatedUsing = OnRep_Message)
    FString Message;

    UFUNCTION()
    void OnRep_Message();

    TWeakObjectPtr<UGameViewportClient> NoticeViewport;
    TSharedPtr<SWidget> NoticeWidget;
};
