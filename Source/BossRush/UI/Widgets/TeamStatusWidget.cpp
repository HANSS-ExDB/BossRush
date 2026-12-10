// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Widgets/TeamStatusWidget.h"
#include "Components/PanelWidget.h"

DEFINE_LOG_CATEGORY_STATIC(LogTeamStatusWidget, Log, All);

void UTeamStatusWidget::NativeDestruct()
{
    ClearMembers();

    Super::NativeDestruct();
}

void UTeamStatusWidget::AddOrUpdateMember(int32 InMemberId, const FText& InName)
{
    if (UTeamMemberStatusWidget* Existing = FindMemberWidget(InMemberId))
    {
        Existing->SetMemberName(InName);
        return;
    }

    if (!MemberListPanel)
    {
        return;
    }

    if (!MemberWidgetClass)
    {
        UE_LOG(LogTeamStatusWidget, Warning, TEXT("%s: MemberWidgetClass가 지정되지 않았습니다."), *GetName());
        return;
    }

    if (MemberWidgets.Num() >= MaxMembers)
    {
        UE_LOG(LogTeamStatusWidget, Warning, TEXT("%s: 최대 팀원 수(%d)를 넘어 %d번 팀원을 추가하지 않습니다."), *GetName(), MaxMembers, InMemberId);
        return;
    }

    UTeamMemberStatusWidget* NewWidget = CreateWidget<UTeamMemberStatusWidget>(this, MemberWidgetClass);
    if (!NewWidget)
    {
        return;
    }

    MemberListPanel->AddChild(NewWidget);
    NewWidget->SetMemberName(InName);
    MemberWidgets.Add(InMemberId, NewWidget);
}

void UTeamStatusWidget::RemoveMember(int32 InMemberId)
{
    TObjectPtr<UTeamMemberStatusWidget> Removed;
    if (MemberWidgets.RemoveAndCopyValue(InMemberId, Removed) && Removed)
    {
        Removed->RemoveFromParent();
    }
}

void UTeamStatusWidget::ClearMembers()
{
    for (const TPair<int32, TObjectPtr<UTeamMemberStatusWidget>>& Pair : MemberWidgets)
    {
        if (Pair.Value)
        {
            Pair.Value->RemoveFromParent();
        }
    }

    MemberWidgets.Empty();
}

void UTeamStatusWidget::UpdateMemberHealth(int32 InMemberId, float InCurrent, float InMax)
{
    if (UTeamMemberStatusWidget* MemberWidget = FindMemberWidget(InMemberId))
    {
        MemberWidget->UpdateHealth(InCurrent, InMax);
    }
}

void UTeamStatusWidget::SetMemberState(int32 InMemberId, ETeamMemberHUDState InState)
{
    if (UTeamMemberStatusWidget* MemberWidget = FindMemberWidget(InMemberId))
    {
        MemberWidget->SetMemberState(InState);
    }
}

void UTeamStatusWidget::UpdateMemberStateProgress(int32 InMemberId, float InProgress)
{
    if (UTeamMemberStatusWidget* MemberWidget = FindMemberWidget(InMemberId))
    {
        MemberWidget->UpdateStateProgress(InProgress);
    }
}

bool UTeamStatusWidget::HasMember(int32 InMemberId) const
{
    return MemberWidgets.Contains(InMemberId);
}

UTeamMemberStatusWidget* UTeamStatusWidget::FindMemberWidget(int32 InMemberId) const
{
    const TObjectPtr<UTeamMemberStatusWidget>* Found = MemberWidgets.Find(InMemberId);
    return Found ? Found->Get() : nullptr;
}
