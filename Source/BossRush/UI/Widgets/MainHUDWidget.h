// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MainHUDWidget.generated.h"

class UProgressBar;
class UTextBlock;
class UImage;
class UWidget;
class UTeamStatusWidget;
class UBossHealthBarWidget;

// 히트마커 종류 (색상 구분용)
UENUM(BlueprintType)
enum class EHUDHitMarkerType : uint8
{
    Normal      UMETA(DisplayName = "Normal"),
    Headshot    UMETA(DisplayName = "Headshot"),
    Kill        UMETA(DisplayName = "Kill"),
    WeakPoint   UMETA(DisplayName = "WeakPoint")
};

/*
메인 HUD 위젯 베이스 클래스. (WBP_MainHUD의 부모)
WBP에서 아래 BindWidget 멤버와 같은 이름의 위젯을 배치하면 C++ 포인터에 자동으로 연결된다.
값 갱신은 Update/Set/Show 함수로만 하고, Tick 폴링은 하지 않는다.
다른 파트 델리게이트 바인딩은 인터페이스가 확정된 뒤 추가한다.
*/
UCLASS(Abstract)
class BOSSRUSH_API UMainHUDWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // 체력바와 "현재 / 최대" 텍스트 갱신
    UFUNCTION(BlueprintCallable, Category = "HUD|Health")
    void UpdateHealth(float InCurrent, float InMax);

    // 탄약 텍스트 갱신 (탄창 / 예비탄)
    UFUNCTION(BlueprintCallable, Category = "HUD|Ammo")
    void UpdateAmmo(int32 InCurrent, int32 InReserve);

    // 재장전 표시 on/off
    UFUNCTION(BlueprintCallable, Category = "HUD|Ammo")
    void SetReloading(bool bInReloading);

    // 탄퍼짐 값으로 크로스헤어 네 조각의 간격 조절
    UFUNCTION(BlueprintCallable, Category = "HUD|Crosshair")
    void UpdateSpread(float InSpread);

    // 조준(ADS) 중에는 크로스헤어 숨김
    UFUNCTION(BlueprintCallable, Category = "HUD|Crosshair")
    void SetADS(bool bInADS);

    // 히트마커를 잠깐 표시 (종류별 색상)
    UFUNCTION(BlueprintCallable, Category = "HUD|Hit")
    void ShowHitMarker(EHUDHitMarkerType InType);

    // 피격 표시를 잠깐 표시
    UFUNCTION(BlueprintCallable, Category = "HUD|Hit")
    void ShowDamageIndicator();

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

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

    // ---- 체력 ----
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UProgressBar> HealthBar;

    // 체력 감소 흔적. 피격 후 잠시 뒤 HealthBar 값까지 서서히 줄어든다
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UProgressBar> HealthTrailBar;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> CurrentHealthText;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> MaxHealthText;

    // ---- 탄약 ----
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> AmmoCurrentText;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> AmmoReserveText;

    // "RELOADING" 같은 재장전 표시 (없어도 동작)
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UWidget> ReloadIndicator;

    // ---- 크로스헤어 ----
    // 네 조각을 감싸는 부모 (ADS 때 통째로 숨김)
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UWidget> CrosshairRoot;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UWidget> CrosshairTop;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UWidget> CrosshairBottom;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UWidget> CrosshairLeft;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UWidget> CrosshairRight;

    // ---- 히트 / 피격 ----
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UImage> HitMarkerImage;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UWidget> DamageIndicator;

    // ---- 팀원 상태 ----
    // WBP_TeamStatus 인스턴스를 이 이름으로 배치 (없어도 동작)
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTeamStatusWidget> TeamStatusPanel;

    // ---- 보스 체력 ----
    // WBP_BossHealthBar 인스턴스를 이 이름으로 배치 (없어도 동작)
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UBossHealthBarWidget> BossHealthPanel;

    // ---- 디자이너 조절값 ----
    // 피격 후 트레일이 줄어들기 시작할 때까지 대기 시간 (초)
    UPROPERTY(EditDefaultsOnly, Category = "HUD|Health")
    float HealthTrailDelay = 0.5f;

    // 트레일이 줄어드는 속도 (초당 비율, 1.0 = 1초에 체력바 전체 길이)
    UPROPERTY(EditDefaultsOnly, Category = "HUD|Health")
    float HealthTrailDrainSpeed = 0.5f;

    // 트레일 갱신 주기 (초). Tick 대신 이 간격의 반복 타이머로 보간
    UPROPERTY(EditDefaultsOnly, Category = "HUD|Health")
    float HealthTrailUpdateInterval = 0.016f;

    // 탄퍼짐 0일 때 중심에서 각 조각까지의 거리 (px)
    UPROPERTY(EditDefaultsOnly, Category = "HUD|Crosshair")
    float CrosshairBaseOffset = 8.0f;

    // 탄퍼짐 1당 추가로 벌어지는 거리 (px)
    UPROPERTY(EditDefaultsOnly, Category = "HUD|Crosshair")
    float SpreadToPixel = 20.0f;

    UPROPERTY(EditDefaultsOnly, Category = "HUD|Hit")
    FLinearColor HitMarkerNormalColor = FLinearColor::White;

    UPROPERTY(EditDefaultsOnly, Category = "HUD|Hit")
    FLinearColor HitMarkerHeadshotColor = FLinearColor(1.0f, 0.8f, 0.0f);

    UPROPERTY(EditDefaultsOnly, Category = "HUD|Hit")
    FLinearColor HitMarkerKillColor = FLinearColor::Red;

    // 보스 약점(WeakPoint) 히트 색
    UPROPERTY(EditDefaultsOnly, Category = "HUD|Hit")
    FLinearColor HitMarkerWeakPointColor = FLinearColor(1.0f, 0.4f, 0.0f);

    UPROPERTY(EditDefaultsOnly, Category = "HUD|Hit")
    float HitMarkerDuration = 0.15f;

    // 피격 표시가 불투명(1)에서 투명(0)까지 사라지는 시간 (초)
    UPROPERTY(EditDefaultsOnly, Category = "HUD|Hit")
    float DamageIndicatorDuration = 0.4f;

    // 피격 표시 페이드 갱신 주기 (초)
    UPROPERTY(EditDefaultsOnly, Category = "HUD|Hit")
    float DamageIndicatorUpdateInterval = 0.016f;

private:
    void HideHitMarker();
    void HideDamageIndicator();
    void StepDamageIndicatorFade();

    // 피격 표시 페이드 시작 시각 (월드 시간, 초)
    float DamageIndicatorStartTime = 0.0f;
    void StartHealthTrailDrain();
    void StepHealthTrail();
    void StopHealthTrail();
    void SetHealthTrailPercent(float InPercent);

    // 현재 체력 비율 (0~1)
    float HealthPercent = 1.0f;

    // 트레일 바 비율 (0~1). 항상 HealthPercent 이상
    float HealthTrailPercent = 1.0f;

    FTimerHandle HealthTrailDelayTimerHandle;
    FTimerHandle HealthTrailStepTimerHandle;
    FTimerHandle HitMarkerTimerHandle;
    FTimerHandle DamageIndicatorTimerHandle;
};
