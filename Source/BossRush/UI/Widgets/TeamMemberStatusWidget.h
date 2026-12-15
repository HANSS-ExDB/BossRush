// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TeamMemberStatusWidget.generated.h"

class UProgressBar;
class UTextBlock;
class UWidget;

// 팀원 HUD에 표시할 생존 상태
UENUM(BlueprintType)
enum class ETeamMemberHUDState : uint8
{
    Alive           UMETA(DisplayName = "Alive"),
    Downed          UMETA(DisplayName = "Downed"),
    BeingRevived    UMETA(DisplayName = "Being Revived"),
    Dead            UMETA(DisplayName = "Dead")
};

/*
팀원 한 명의 상태 줄 위젯 베이스 클래스. (WBP_TeamMemberStatus의 부모)
이름, 체력바, 무력화(다운)/구출/사망 상태를 표시한다.
값 갱신은 Set/Update 함수로만 하고, Tick 폴링은 하지 않는다.
*/
UCLASS(Abstract)
class BOSSRUSH_API UTeamMemberStatusWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "HUD|Team")
    void SetMemberName(const FText& InName);

    UFUNCTION(BlueprintCallable, Category = "HUD|Team")
    void UpdateHealth(float InCurrent, float InMax);

    UFUNCTION(BlueprintCallable, Category = "HUD|Team")
    void SetMemberState(ETeamMemberHUDState InState);

    // 다운 중에는 출혈 남은 비율, 구출 중에는 구출 진행 비율 (0~1)
    UFUNCTION(BlueprintCallable, Category = "HUD|Team")
    void UpdateStateProgress(float InProgress);

    UFUNCTION(BlueprintPure, Category = "HUD|Team")
    ETeamMemberHUDState GetMemberState() const
    {
        return MemberState;
    }

protected:
    virtual void NativeConstruct() override;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> MemberNameText;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UProgressBar> MemberHealthBar;

    // 현재 체력 숫자 (없어도 동작)
    // MemberMaxHealthText가 없으면 "75 / 100" 형식으로 최대 체력까지 함께 표시
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> MemberHealthText;

    // 최대 체력 숫자 (없어도 동작, 메인 HUD의 MaxHealthText와 같은 방식)
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> MemberMaxHealthText;

    // 다운/구출 중일 때만 보이는 표시 묶음 (아이콘 등)
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UWidget> DownedIndicator;

    // 출혈 타이머 또는 구출 진행도
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UProgressBar> StateProgressBar;

    // "DOWNED" / "REVIVING" / "DEAD" 문구
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> StateText;

    // 사망 시 보이는 표시 (해골 아이콘 등)
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UWidget> DeadIndicator;

    // ---- 디자이너 조절값 ----
    UPROPERTY(EditDefaultsOnly, Category = "HUD|Team")
    FLinearColor HealthNormalColor = FLinearColor(0.2f, 0.85f, 0.3f);

    // 체력 비율이 LowHealthThreshold 이하일 때 체력바 색
    UPROPERTY(EditDefaultsOnly, Category = "HUD|Team")
    FLinearColor HealthLowColor = FLinearColor(1.0f, 0.6f, 0.0f);

    UPROPERTY(EditDefaultsOnly, Category = "HUD|Team", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float LowHealthThreshold = 0.3f;

    UPROPERTY(EditDefaultsOnly, Category = "HUD|Team")
    FLinearColor DownedColor = FLinearColor(0.9f, 0.1f, 0.1f);

    UPROPERTY(EditDefaultsOnly, Category = "HUD|Team")
    FLinearColor RevivingColor = FLinearColor(0.2f, 0.6f, 1.0f);

    UPROPERTY(EditDefaultsOnly, Category = "HUD|Team")
    FLinearColor DeadColor = FLinearColor(0.4f, 0.4f, 0.4f);

    // 사망 시 줄 전체 투명도
    UPROPERTY(EditDefaultsOnly, Category = "HUD|Team", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float DeadRenderOpacity = 0.5f;

    UPROPERTY(EditDefaultsOnly, Category = "HUD|Team")
    FText DownedLabel = NSLOCTEXT("TeamHUD", "Downed", "DOWNED");

    UPROPERTY(EditDefaultsOnly, Category = "HUD|Team")
    FText RevivingLabel = NSLOCTEXT("TeamHUD", "Reviving", "REVIVING");

    UPROPERTY(EditDefaultsOnly, Category = "HUD|Team")
    FText DeadLabel = NSLOCTEXT("TeamHUD", "Dead", "DEAD");

private:
    // 상태와 체력 비율에 맞춰 색/표시 요소를 다시 적용
    void RefreshVisuals();

    ETeamMemberHUDState MemberState = ETeamMemberHUDState::Alive;

    // 현재 체력 비율 (0~1)
    float HealthPercent = 1.0f;
};
