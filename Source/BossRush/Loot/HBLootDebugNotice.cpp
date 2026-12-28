#include "Loot/HBLootDebugNotice.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"

AHBLootDebugNotice::AHBLootDebugNotice()
{
    bReplicates = true;
    bOnlyRelevantToOwner = true;
    PrimaryActorTick.bCanEverTick = false;
    InitialLifeSpan = 10.0f;
}

void AHBLootDebugNotice::GetLifetimeReplicatedProps(
    TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(AHBLootDebugNotice, Message, COND_OwnerOnly);
}

void AHBLootDebugNotice::InitializeNotice(const FString& InMessage)
{
    if (!HasAuthority()) return;
    Message = InMessage;
    ForceNetUpdate();

    // 호스트 자신이 상자를 열었을 때만 서버 창에 표시한다.
    const APlayerController* PC = Cast<APlayerController>(GetOwner());
    if (PC && PC->IsLocalController())
    {
        OnRep_Message();
    }
}

void AHBLootDebugNotice::OnRep_Message()
{
#if !UE_BUILD_SHIPPING
    if (Message.IsEmpty() || NoticeWidget.IsValid() || !GetWorld()) return;

    // 각 PIE 월드의 뷰포트를 사용해 다른 플레이어 창과 분리한다.
    const TCHAR* RoleLabel = GetNetMode() == NM_Client ? TEXT("Client") : TEXT("Host");
    UE_LOG(LogTemp, Log, TEXT("LootReceived [%s] %s"), RoleLabel,
        *Message.Replace(TEXT("\n"), TEXT(" | ")));

    UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
    if (!Viewport)
    {
        UE_LOG(LogTemp, Warning, TEXT("LootReceived: No viewport"));
        return;
    }

    NoticeViewport = Viewport;
    NoticeWidget = SNew(SBorder)
        .Visibility(EVisibility::HitTestInvisible)
        .BorderImage(FCoreStyle::Get().GetBrush("NoBorder"))
        .Padding(FMargin(24.f, 90.f, 0.f, 0.f))
        .HAlign(HAlign_Left)
        .VAlign(VAlign_Top)
        [
            SNew(STextBlock)
            .Text(FText::FromString(Message))
            .Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
            .ColorAndOpacity(FLinearColor::Yellow)
            .ShadowOffset(FVector2D(2.f, 2.f))
            .ShadowColorAndOpacity(FLinearColor::Black)
        ];
    Viewport->AddViewportWidgetContent(NoticeWidget.ToSharedRef(), 1000);
#endif
}

void AHBLootDebugNotice::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    // 서버에서 10초 뒤 액터가 사라지거나 맵을 벗어나면 화면도 정리한다.
    if (NoticeViewport.IsValid() && NoticeWidget.IsValid())
    {
        NoticeViewport->RemoveViewportWidgetContent(NoticeWidget.ToSharedRef());
    }
    NoticeWidget.Reset();
    Super::EndPlay(EndPlayReason);
}
