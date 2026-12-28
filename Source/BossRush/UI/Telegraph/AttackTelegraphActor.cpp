// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Telegraph/AttackTelegraphActor.h"
#include "Components/DecalComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogAttackTelegraph, Log, All);

namespace AttackTelegraphParam
{
    // M_AttackTelegraph의 파라미터 이름과 같아야 한다
    const FName Shape(TEXT("Shape"));
    const FName HalfLength(TEXT("HalfLength"));
    const FName HalfWidth(TEXT("HalfWidth"));
    const FName ConeHalfAngle(TEXT("ConeHalfAngle"));
    const FName InnerRadius(TEXT("InnerRadius"));
    const FName Fill(TEXT("Fill"));
    const FName Opacity(TEXT("Opacity"));
}

AAttackTelegraphActor::AAttackTelegraphActor()
{
    PrimaryActorTick.bCanEverTick = false;
    bReplicates = false;

    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    SetRootComponent(SceneRoot);

    // 데칼은 로컬 X 방향으로 투영한다. 아래를 보게 눕히면 로컬 Z가 액터의 앞, 로컬 Y가 오른쪽이 된다
    TelegraphDecal = CreateDefaultSubobject<UDecalComponent>(TEXT("TelegraphDecal"));
    TelegraphDecal->SetupAttachment(SceneRoot);
    TelegraphDecal->SetRelativeRotation(FRotator(-90.0f, 0.0f, 0.0f));

    // 멀리서도 사라지지 않게 화면 크기 페이드를 끈다
    TelegraphDecal->FadeScreenSize = 0.0f;
}

void AAttackTelegraphActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(StepTimerHandle);
    }

    Super::EndPlay(EndPlayReason);
}

void AAttackTelegraphActor::StartTelegraph(const FAttackTelegraphSpec& InSpec, const FVector& InOrigin, float InYaw, double InHitServerTime)
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    if (!TelegraphMaterial)
    {
        UE_LOG(LogAttackTelegraph, Warning, TEXT("%s: TelegraphMaterial이 지정되지 않았습니다."), *GetName());
        Destroy();
        return;
    }

    TelegraphMID = UMaterialInstanceDynamic::Create(TelegraphMaterial, this);
    TelegraphDecal->SetDecalMaterial(TelegraphMID);
    ApplyShape(InSpec, InOrigin, InYaw);

    TelegraphDuration = FMath::Max(static_cast<double>(InSpec.Duration), 0.0);

    // 판정 서버 시간을 받았으면 전송 지연만큼 이미 지난 것으로 보고 남은 시간만 채운다
    double RemainingTime = TelegraphDuration;
    const AGameStateBase* GameState = World->GetGameState();
    if (InHitServerTime > 0.0 && GameState)
    {
        RemainingTime = FMath::Clamp(InHitServerTime - GameState->GetServerWorldTimeSeconds(), 0.0, TelegraphDuration);
    }
    LocalHitTime = World->GetTimeSeconds() + RemainingTime;

    World->GetTimerManager().SetTimer(StepTimerHandle, this, &AAttackTelegraphActor::StepTelegraph, UpdateInterval, true);
    StepTelegraph();
}

FVector AAttackTelegraphActor::FindFloorLocation(const FVector& InOrigin) const
{
    const UWorld* World = GetWorld();
    if (!World)
    {
        return InOrigin;
    }

    // 고정 지형만 찾는다 (캐릭터 위에 얹히지 않게)
    FHitResult Hit;
    const FVector TraceStart = InOrigin + FVector(0.0, 0.0, 50.0);
    const FVector TraceEnd = InOrigin - FVector(0.0, 0.0, FloorTraceDistance);
    const FCollisionObjectQueryParams ObjectParams(ECC_WorldStatic);
    const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(AttackTelegraphFloor), false, this);

    return World->LineTraceSingleByObjectType(Hit, TraceStart, TraceEnd, ObjectParams, QueryParams) ? Hit.ImpactPoint : InOrigin;
}

void AAttackTelegraphActor::ApplyShape(const FAttackTelegraphSpec& InSpec, const FVector& InOrigin, float InYaw)
{
    // 옮기는 거리는 기준 방향을 따라 돌리고, 그리는 방향에만 YawOffset을 더한다
    const FVector StartLocation = InOrigin + FRotator(0.0, InYaw, 0.0).RotateVector(FVector(InSpec.LocalOffset, 0.0));
    const FRotator Facing(0.0, InYaw + InSpec.YawOffset, 0.0);

    // 데이터 테이블에서 잘못된 값이 들어와도 그릴 수 있는 범위로 제한한다
    const float Radius = FMath::Max(InSpec.Radius, 1.0f);

    // 원·부채꼴은 시작점이 가운데인 정사각형, 사각형은 시작점에서 앞으로 뻗은 직사각형에 그린다
    FVector Center = FindFloorLocation(StartLocation);
    float HalfLength = Radius;
    float HalfWidth = Radius;
    if (InSpec.Shape == EAttackTelegraphShape::Rectangle)
    {
        HalfLength = FMath::Max(InSpec.RectLength, 1.0f) * 0.5f;
        HalfWidth = FMath::Max(InSpec.RectWidth, 1.0f) * 0.5f;
        Center += Facing.Vector() * HalfLength;
    }

    SetActorLocationAndRotation(Center, Facing);
    TelegraphDecal->DecalSize = FVector(ProjectionHalfHeight, HalfWidth, HalfLength);
    TelegraphDecal->MarkRenderStateDirty();

    TelegraphMID->SetScalarParameterValue(AttackTelegraphParam::Shape, static_cast<float>(InSpec.Shape));
    TelegraphMID->SetScalarParameterValue(AttackTelegraphParam::HalfLength, HalfLength);
    TelegraphMID->SetScalarParameterValue(AttackTelegraphParam::HalfWidth, HalfWidth);
    TelegraphMID->SetScalarParameterValue(AttackTelegraphParam::ConeHalfAngle, FMath::DegreesToRadians(FMath::Clamp(InSpec.ConeAngle, 1.0f, 359.0f) * 0.5f));

    // 안쪽 반지름이 바깥에 붙어 띠가 사라지지 않게 제한한다
    const float InnerRadius = InSpec.Shape == EAttackTelegraphShape::Cone ? FMath::Clamp(InSpec.InnerRadius, 0.0f, Radius * 0.95f) : 0.0f;
    TelegraphMID->SetScalarParameterValue(AttackTelegraphParam::InnerRadius, InnerRadius);
}

void AAttackTelegraphActor::StepTelegraph()
{
    const UWorld* World = GetWorld();
    if (!World || !TelegraphMID)
    {
        return;
    }

    const double TimeToHit = LocalHitTime - World->GetTimeSeconds();
    const double Fill = TelegraphDuration > 0.0 ? 1.0 - TimeToHit / TelegraphDuration : 1.0;
    const double Opacity = 1.0 + FMath::Min(TimeToHit, 0.0) / FMath::Max(static_cast<double>(FadeOutDuration), UE_DOUBLE_KINDA_SMALL_NUMBER);

    if (Opacity <= 0.0)
    {
        Destroy();
        return;
    }

    TelegraphMID->SetScalarParameterValue(AttackTelegraphParam::Fill, static_cast<float>(FMath::Clamp(Fill, 0.0, 1.0)));
    TelegraphMID->SetScalarParameterValue(AttackTelegraphParam::Opacity, static_cast<float>(Opacity));
}
