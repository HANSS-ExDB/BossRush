// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Engine/DataTable.h"
#include "LoadingScreenWidget.generated.h"

class UImage;
class UProgressBar;
class UTextBlock;
class UTexture2D;

// 맵 하나의 로딩 화면 표시 내용. DT_LoadingMapInfo의 행이며, Row Name은 맵 이름(L_Arena_01)이다
USTRUCT(BlueprintType)
struct FLoadingScreenMapInfo : public FTableRowBase
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading")
    FText Title;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading")
    FText Description;

    // 비워 두면 WBP에 넣어 둔 기본 배경을 그대로 쓴다
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading")
    TObjectPtr<UTexture2D> Background;
};

/*
로딩 화면 위젯 베이스 클래스. (WBP_LoadingScreen의 부모)
맵 이름, 설명, 배경, 진행률, 팁을 표시만 한다. 언제 띄우고 내릴지는 ULoadingScreenSubsystem이 정한다.
*/
UCLASS(Abstract)
class BOSSRUSH_API ULoadingScreenWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    ULoadingScreenWidget(const FObjectInitializer& ObjectInitializer);

    // 이동할 맵에 맞춰 내용을 채우고 진행률을 0으로 되돌린다. InMapName은 경로를 뺀 이름 (예: L_Arena_01)
    UFUNCTION(BlueprintCallable, Category = "Loading")
    void SetupForMap(FName InMapName);

    // 진행률 (0~1)
    UFUNCTION(BlueprintCallable, Category = "Loading")
    void SetProgress(float InProgress);

protected:
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> MapNameText;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UProgressBar> LoadingProgressBar;

    // 아래는 없어도 동작
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> MapDescriptionText;

    // "64%" 같은 진행률 문구
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> ProgressText;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> TipText;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UImage> BackgroundImage;

    // ---- 디자이너 조절값 ----
    // 맵별 표시 내용 (DT_LoadingMapInfo 지정)
    UPROPERTY(EditDefaultsOnly, Category = "Loading", meta = (RequiredAssetDataTags = "RowStructure=/Script/BossRush.LoadingScreenMapInfo"))
    TObjectPtr<UDataTable> MapInfoTable;

    // MapInfoTable에 없는 맵(테스트 맵 등)에 쓰는 내용
    UPROPERTY(EditDefaultsOnly, Category = "Loading")
    FLoadingScreenMapInfo DefaultMapInfo;

    // 화면을 띄울 때마다 하나를 무작위로 표시
    UPROPERTY(EditDefaultsOnly, Category = "Loading")
    TArray<FText> Tips;
};
