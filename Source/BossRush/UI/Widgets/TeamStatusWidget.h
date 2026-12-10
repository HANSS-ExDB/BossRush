// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/Widgets/TeamMemberStatusWidget.h"
#include "TeamStatusWidget.generated.h"

class UPanelWidget;

/*
팀원 상태 패널 위젯 베이스 클래스. (WBP_TeamStatus의 부모)
팀원 ID(추후 APlayerState::GetPlayerId 사용 예정)별로 UTeamMemberStatusWidget 줄을 만들어 MemberListPanel에 쌓는다.
로컬 플레이어 본인은 넣지 않는다. (본인 체력은 메인 HUD가 표시)
다른 파트 델리게이트 바인딩은 인터페이스가 확정된 뒤 추가하고, 지금은 아래 함수로만 값을 넣는다.
*/
UCLASS(Abstract)
class BOSSRUSH_API UTeamStatusWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // 팀원 줄을 추가 (이미 있으면 이름만 갱신)
    UFUNCTION(BlueprintCallable, Category = "HUD|Team")
    void AddOrUpdateMember(int32 InMemberId, const FText& InName);

    UFUNCTION(BlueprintCallable, Category = "HUD|Team")
    void RemoveMember(int32 InMemberId);

    UFUNCTION(BlueprintCallable, Category = "HUD|Team")
    void ClearMembers();

    UFUNCTION(BlueprintCallable, Category = "HUD|Team")
    void UpdateMemberHealth(int32 InMemberId, float InCurrent, float InMax);

    UFUNCTION(BlueprintCallable, Category = "HUD|Team")
    void SetMemberState(int32 InMemberId, ETeamMemberHUDState InState);

    UFUNCTION(BlueprintCallable, Category = "HUD|Team")
    void UpdateMemberStateProgress(int32 InMemberId, float InProgress);

    UFUNCTION(BlueprintPure, Category = "HUD|Team")
    bool HasMember(int32 InMemberId) const;

    UFUNCTION(BlueprintPure, Category = "HUD|Team")
    int32 GetMemberCount() const
    {
        return MemberWidgets.Num();
    }

protected:
    virtual void NativeDestruct() override;

    // 팀원 줄이 쌓이는 부모 패널 (VerticalBox 권장)
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UPanelWidget> MemberListPanel;

    // 팀원 한 줄로 생성할 위젯 (WBP_TeamMemberStatus 지정)
    UPROPERTY(EditDefaultsOnly, Category = "HUD|Team")
    TSubclassOf<UTeamMemberStatusWidget> MemberWidgetClass;

    // 표시할 최대 팀원 수 (4인 협동 기준 본인 제외 3)
    UPROPERTY(EditDefaultsOnly, Category = "HUD|Team", meta = (ClampMin = "1"))
    int32 MaxMembers = 3;

private:
    UTeamMemberStatusWidget* FindMemberWidget(int32 InMemberId) const;

    UPROPERTY(Transient)
    TMap<int32, TObjectPtr<UTeamMemberStatusWidget>> MemberWidgets;
};
