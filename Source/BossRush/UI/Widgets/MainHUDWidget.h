// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/Widgets/CrosshairWidget.h"
#include "MainHUDWidget.generated.h"

class UWidget;
class UTeamStatusWidget;
class UBossHealthBarWidget;
class UPlayerHealthWidget;
class UAmmoWidget;
class UInteractPromptWidget;

/*
메인 HUD 위젯 베이스 클래스. (WBP_MainHUD의 부모)
전투 중 항상 떠 있는 HUD 묶음. 체력·탄약·크로스헤어·팀원·보스 체력바·상호작용 안내 부품을 자식으로 포함하고,
Update/Set/Show 함수로 받은 값을 해당 부품에 넘긴다. 화면 전체 피격 표시만 직접 그린다.
WBP에서 아래 BindWidget 멤버와 같은 이름의 위젯을 배치하면 C++ 포인터에 자동으로 연결된다.
Tick 폴링은 하지 않는다.
*/
UCLASS(Abstract)
class BOSSRUSH_API UMainHUDWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // 체력 갱신. 실제 표시는 PlayerHealthPanel(UPlayerHealthWidget)이 한다
    UFUNCTION(BlueprintCallable, Category = "HUD|Health")
    void UpdateHealth(float InCurrent, float InMax);

    // 탄약 갱신 (탄창 / 예비탄). 실제 표시는 AmmoPanel(UAmmoWidget)이 한다
    UFUNCTION(BlueprintCallable, Category = "HUD|Ammo")
    void UpdateAmmo(int32 InCurrent, int32 InReserve);

    // 재장전 표시 on/off. AmmoPanel에 넘긴다
    UFUNCTION(BlueprintCallable, Category = "HUD|Ammo")
    void SetReloading(bool bInReloading);

    // 탄퍼짐 갱신. CrosshairPanel에 넘긴다
    UFUNCTION(BlueprintCallable, Category = "HUD|Crosshair")
    void UpdateSpread(float InSpread);

    // 조준(ADS) 상태. CrosshairPanel에 넘긴다
    UFUNCTION(BlueprintCallable, Category = "HUD|Crosshair")
    void SetADS(bool bInADS);

    // 히트마커 표시. CrosshairPanel에 넘긴다
    UFUNCTION(BlueprintCallable, Category = "HUD|Hit")
    void ShowHitMarker(EHUDHitMarkerType InType);

    // 화면 전체 피격 표시를 잠깐 띄운다
    UFUNCTION(BlueprintCallable, Category = "HUD|Hit")
    void ShowDamageIndicator();

    // 상호작용 안내 문구 표시. InteractPromptPanel에 넘긴다
    UFUNCTION(BlueprintCallable, Category = "HUD|Interact")
    void ShowInteractPrompt(const FText& InKeyText, const FText& InPromptText);

    UFUNCTION(BlueprintCallable, Category = "HUD|Interact")
    void HideInteractPrompt();

    UFUNCTION(BlueprintPure, Category = "HUD|Health")
    UPlayerHealthWidget* GetPlayerHealthPanel() const
    {
        return PlayerHealthPanel;
    }

    UFUNCTION(BlueprintPure, Category = "HUD|Ammo")
    UAmmoWidget* GetAmmoPanel() const
    {
        return AmmoPanel;
    }

    UFUNCTION(BlueprintPure, Category = "HUD|Crosshair")
    UCrosshairWidget* GetCrosshairPanel() const
    {
        return CrosshairPanel;
    }

    // 팀원 상태 패널 (WBP에 TeamStatusPanel이 없으면 nullptr)
    UFUNCTION(BlueprintPure, Category = "HUD|Team")
    UTeamStatusWidget* GetTeamStatusPanel() const
    {
        return TeamStatusPanel;
    }

    // 보스 체력바 (WBP에 BossHealthPanel이 없으면 nullptr)
    UFUNCTION(BlueprintPure, Category = "HUD|Boss")
    UBossHealthBarWidget* GetBossHealthPanel() const
    {
        return BossHealthPanel;
    }

    // 상호작용 안내 문구 (WBP에 InteractPromptPanel이 없으면 nullptr)
    UFUNCTION(BlueprintPure, Category = "HUD|Interact")
    UInteractPromptWidget* GetInteractPromptPanel() const
    {
        return InteractPromptPanel;
    }

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

    // 체력 부품 (WBP_PlayerHealth). 체력바·숫자·트레일은 이 위젯이 그린다.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UPlayerHealthWidget> PlayerHealthPanel;

    // 탄약 부품 (WBP_Ammo). 잔탄·예비 탄약·무기 아이콘·재장전 표시는 이 위젯이 그린다.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UAmmoWidget> AmmoPanel;

    // 크로스헤어 부품 (WBP_Crosshair). 탄퍼짐·ADS·히트마커는 이 위젯이 그린다.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UCrosshairWidget> CrosshairPanel;

    // 화면 전체 피격 표시 (가장자리 붉은 비네트 등)
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UWidget> DamageIndicator;

    // WBP_TeamStatus 인스턴스를 이 이름으로 배치 (없어도 동작)
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTeamStatusWidget> TeamStatusPanel;

    // WBP_BossHealthBar 인스턴스를 이 이름으로 배치 (없어도 동작)
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UBossHealthBarWidget> BossHealthPanel;

    // WBP_InteractPrompt 인스턴스를 이 이름으로 배치 (없어도 동작)
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UInteractPromptWidget> InteractPromptPanel;

    // 피격 표시가 불투명(1)에서 투명(0)까지 사라지는 시간 (초)
    UPROPERTY(EditDefaultsOnly, Category = "HUD|Hit")
    float DamageIndicatorDuration = 0.4f;

    // 피격 표시 페이드 갱신 주기 (초)
    UPROPERTY(EditDefaultsOnly, Category = "HUD|Hit")
    float DamageIndicatorUpdateInterval = 0.016f;

private:
    void HideDamageIndicator();
    void StepDamageIndicatorFade();

    // 피격 표시 페이드 시작 시각 (월드 시간, 초)
    float DamageIndicatorStartTime = 0.0f;

    FTimerHandle DamageIndicatorTimerHandle;
};
