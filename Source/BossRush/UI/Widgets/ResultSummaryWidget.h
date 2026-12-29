// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ResultSummaryWidget.generated.h"

class UImage;
class UTextBlock;
class UTexture2D;

// 러시 한 번의 결과 (표시용)
USTRUCT(BlueprintType)
struct FRushResultViewData
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI|Result")
    bool bCleared = false;

    // 걸린 시간 (초). 모르면 음수
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI|Result")
    float ElapsedSeconds = -1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI|Result")
    int32 DefeatedBossCount = 0;
};

// 성공 또는 실패일 때의 제목 모양
USTRUCT(BlueprintType)
struct FRushResultStyle
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI|Result")
    FText Title;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI|Result")
    FText Subtitle;

    // 아이콘과 제목 밑줄에 입히는 색
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI|Result")
    FLinearColor AccentColor = FLinearColor::White;

    // 비워 두면 WBP에 넣어 둔 아이콘을 그대로 쓴다
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI|Result")
    TObjectPtr<UTexture2D> Icon;
};

/*
결과 화면 위쪽 요약 위젯 베이스 클래스. (WBP_ResultSummary의 부모)
클리어 여부, 걸린 시간, 처치한 보스 수를 그린다. 값은 SetResult로만 받는다.
*/
UCLASS(Abstract)
class BOSSRUSH_API UResultSummaryWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UResultSummaryWidget(const FObjectInitializer& ObjectInitializer);

    UFUNCTION(BlueprintCallable, Category = "UI|Result")
    void SetResult(const FRushResultViewData& InResult);

protected:
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> TitleText;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> TimeText;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> BossCountText;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> SubtitleText;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UImage> ResultIcon;

    // 제목 밑줄 (흰색 텍스처에 AccentColor를 입힌다)
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UImage> TitleLine;

    UPROPERTY(EditDefaultsOnly, Category = "UI|Result")
    FRushResultStyle ClearedStyle;

    UPROPERTY(EditDefaultsOnly, Category = "UI|Result")
    FRushResultStyle FailedStyle;

private:
    // 분:초 (한 시간이 넘어도 분으로 센다). 음수면 --:--
    static FText FormatElapsedTime(float InSeconds);
};
