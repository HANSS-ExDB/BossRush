// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CrosshairWidget.generated.h"

class UImage;
class UWidget;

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
크로스헤어 위젯 베이스 클래스. (WBP_Crosshair의 부모)
탄퍼짐에 따라 벌어지는 네 조각 크로스헤어, 히트마커를 가진다. 조준(ADS) 중 숨김 여부는 bHideCrosshairOnADS로 정한다.
UMainHUDWidget이 BindWidget으로 포함하고, 값은 UpdateSpread/SetADS/ShowHitMarker로만 받는다. Tick 폴링은 하지 않는다.
*/
UCLASS(Abstract)
class BOSSRUSH_API UCrosshairWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // 탄퍼짐 값으로 크로스헤어 네 조각의 간격 조절
    UFUNCTION(BlueprintCallable, Category = "HUD|Crosshair")
    void UpdateSpread(float InSpread);

    // 조준(ADS) 상태 전달. bHideCrosshairOnADS가 켜져 있을 때만 조준 중 크로스헤어를 숨긴다.
    UFUNCTION(BlueprintCallable, Category = "HUD|Crosshair")
    void SetADS(bool bInADS);

    // 히트마커를 잠깐 표시 (종류별 색상)
    UFUNCTION(BlueprintCallable, Category = "HUD|Hit")
    void ShowHitMarker(EHUDHitMarkerType InType);

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

    // 네 조각을 감싸는 부모 (bHideCrosshairOnADS일 때 ADS 중 통째로 숨김)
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

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UImage> HitMarkerImage;

    // 탄퍼짐 0일 때 중심에서 각 조각까지의 거리 (px)
    UPROPERTY(EditDefaultsOnly, Category = "HUD|Crosshair")
    float CrosshairBaseOffset = 8.0f;

    // 탄퍼짐 1당 추가로 벌어지는 거리 (px)
    UPROPERTY(EditDefaultsOnly, Category = "HUD|Crosshair")
    float SpreadToPixel = 20.0f;

    // 조준(ADS) 중 크로스헤어를 숨길지 여부.
    // 3인칭 카메라 확대 조준이라 지금은 false(계속 표시). 1인칭 조준기 방식으로 바뀌면 WBP_Crosshair에서 켜면 된다.
    UPROPERTY(EditDefaultsOnly, Category = "HUD|Crosshair")
    bool bHideCrosshairOnADS = false;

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

private:
    void HideHitMarker();

    FTimerHandle HitMarkerTimerHandle;
};
