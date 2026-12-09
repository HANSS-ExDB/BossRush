// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "HUDManager.generated.h"

class UMainHUDWidget;
class UTeamStatusWidget;

/*
로컬 플레이어의 메인 HUD를 소유하는 HUD 클래스.
BeginPlay에서 UMainHUDWidget을 생성해 뷰포트에 추가하고, EndPlay에서 제거한다.
*/
UCLASS()
class BOSSRUSH_API AHUDManager : public AHUD
{
    GENERATED_BODY()

public:
    AHUDManager();

    UFUNCTION(BlueprintPure, Category = "UI")
    UMainHUDWidget* GetMainHUDWidget() const
    {
        return MainHUDWidget;
    }

    // ---- 테스트용 콘솔 명령 (다른 파트 연동 전 더미 확인용, ` 키 콘솔에서 입력) ----
    UFUNCTION(Exec)
    void HUDTestHealth(float InCurrent, float InMax = 100.0f);

    UFUNCTION(Exec)
    void HUDTestAmmo(int32 InCurrent, int32 InReserve);

    UFUNCTION(Exec)
    void HUDTestReload(bool bInReloading);

    UFUNCTION(Exec)
    void HUDTestSpread(float InSpread);

    UFUNCTION(Exec)
    void HUDTestADS(bool bInADS);

    // 0 = Normal, 1 = Headshot, 2 = Kill, 3 = WeakPoint
    UFUNCTION(Exec)
    void HUDTestHit(int32 InType);

    UFUNCTION(Exec)
    void HUDTestDamage();

    // ---- 팀원 상태 테스트 ----
    // 팀원 줄 추가 (이미 있으면 이름 변경). 예: HUDTestTeamAdd 1 Alpha
    UFUNCTION(Exec)
    void HUDTestTeamAdd(int32 InMemberId, const FString& InName);

    UFUNCTION(Exec)
    void HUDTestTeamRemove(int32 InMemberId);

    UFUNCTION(Exec)
    void HUDTestTeamHealth(int32 InMemberId, float InCurrent, float InMax = 100.0f);

    // 0 = Alive, 1 = Downed, 2 = BeingRevived, 3 = Dead
    UFUNCTION(Exec)
    void HUDTestTeamState(int32 InMemberId, int32 InState);

    // 다운 중 출혈 남은 비율 / 구출 중 진행 비율 (0~1)
    UFUNCTION(Exec)
    void HUDTestTeamProgress(int32 InMemberId, float InProgress);

    // 더미 팀원 3명(1~3번)을 한 번에 채움
    UFUNCTION(Exec)
    void HUDTestTeamFill();

    UFUNCTION(Exec)
    void HUDTestTeamClear();

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    // 생성할 메인 HUD 위젯 클래스 (WBP_MainHUD 지정)
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
    TSubclassOf<UMainHUDWidget> MainHUDWidgetClass;

private:
    void CreateMainHUDWidget();
    UTeamStatusWidget* GetTeamStatusPanel() const;

    UPROPERTY(Transient)
    TObjectPtr<UMainHUDWidget> MainHUDWidget;
};
