// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Types/HBRushTypes.h"
#include "UI/Telegraph/AttackTelegraphTypes.h"
#include "HUDManager.generated.h"

class UMainHUDWidget;
class UTeamStatusWidget;
class UBossHealthBarWidget;
class UHBHealthComponent;
class AAttackTelegraphActor;
class APawn;

/*
로컬 플레이어의 메인 HUD를 소유하는 HUD 클래스.
BeginPlay에서 UMainHUDWidget을 생성해 뷰포트에 추가하고, EndPlay에서 제거한다.
소유 컨트롤러의 폰이 바뀔 때마다 그 폰(AHBCharacterBase)의 HealthComponent에
체력바를 다시 바인딩한다. 이전 폰의 바인딩은 해제한다.
*/
UCLASS()
class BOSSRUSH_API AHUDManager : public AHUD
{
    GENERATED_BODY()

public:
    AHUDManager();

    UFUNCTION(BlueprintPure, Category = "UI")
    UMainHUDWidget* GetMainHUDWidget() const
    {
        return MainHUDWidget;
    }

    // ---- 보스 체력바 바인딩 지점 ----
    // 보스 체력 컴포넌트에 보스 체력바를 바인딩하고 표시 (이전 보스 바인딩은 해제).
    // GameState에 현재 보스 참조/방송이 생기면 그 핸들러에서 이 함수를 부른다
    UFUNCTION(BlueprintCallable, Category = "UI|Boss")
    void BindBossHealth(UHBHealthComponent* InHealthComponent, const FText& InBossName);

    // 보스 바인딩을 해제하고 체력바를 숨김
    UFUNCTION(BlueprintCallable, Category = "UI|Boss")
    void UnbindBossHealth();

    // 보스 페이즈 표시 (1부터). Boss 파트의 페이즈 변경 델리게이트가 생기면 그 핸들러에서 부른다
    UFUNCTION(BlueprintCallable, Category = "UI|Boss")
    void SetBossPhase(int32 InPhaseNumber);

    // 약점 노출 표시. Boss 파트의 약점 노출 델리게이트가 생기면 그 핸들러에서 부른다
    UFUNCTION(BlueprintCallable, Category = "UI|Boss")
    void SetBossWeakPointExposed(bool bInExposed);

    // ---- 공격 예고 바인딩 지점 ----
    // 보스 공격 범위를 바닥에 표시 (이 클라이언트에만). 여러 개를 동시에 띄울 수 있다.
    // Boss 파트의 패턴 예고 방송(Multicast)이 생기면 그 핸들러에서 부른다.
    // InSpec은 데이터 테이블 등에서 받은 모양 정보, InOrigin·InYaw는 기준 위치와 방향(보통 보스).
    // 원은 중심, 부채꼴·사각형은 공격이 시작되는 지점이고, 높이는 아래쪽 바닥에 자동으로 맞춘다.
    // InHitServerTime은 공격이 들어가는 서버 시간 (GameState의 GetServerWorldTimeSeconds 기준).
    // 넣으면 늦게 받은 클라이언트도 판정 순간에 맞춰 다 찬다. 0 이하면 지금부터 Duration 동안 찬다
    UFUNCTION(BlueprintCallable, Category = "UI|Boss")
    void ShowAttackTelegraph(const FAttackTelegraphSpec& InSpec, const FVector& InOrigin, float InYaw, double InHitServerTime = 0.0);

    // 떠 있는 공격 예고를 모두 지운다. 보스 단계가 끝나거나 보스가 파괴되면 자동으로 불린다
    UFUNCTION(BlueprintCallable, Category = "UI|Boss")
    void ClearAttackTelegraphs();

#pragma region Test Commands for MainHUDWidget
    // ---- 테스트용 콘솔 명령 (다른 파트 연동 전 더미 확인용, ` 키 콘솔에서 입력) ----
    UFUNCTION(Exec)
    void HUDTestHealth(float InCurrent, float InMax = 100.0f);

    UFUNCTION(Exec)
    void HUDTestAmmo(int32 InCurrent, int32 InReserve);

    UFUNCTION(Exec)
    void HUDTestReload(bool bInReloading);

    UFUNCTION(Exec)
    void HUDTestSpread(float InSpread);

    UFUNCTION(Exec)
    void HUDTestADS(bool bInADS);

    // 0 = Normal, 1 = Headshot, 2 = Kill, 3 = WeakPoint
    UFUNCTION(Exec)
    void HUDTestHit(int32 InType);

    UFUNCTION(Exec)
    void HUDTestDamage();
#pragma endregion

#pragma region Test Commands for TeamStatusWidget
    // ---- 팀원 상태 테스트 ----
    // 팀원 줄 추가 (이미 있으면 이름 변경). 예: HUDTestTeamAdd 1 Alpha
    UFUNCTION(Exec)
    void HUDTestTeamAdd(int32 InMemberId, const FString& InName);

    UFUNCTION(Exec)
    void HUDTestTeamRemove(int32 InMemberId);

    UFUNCTION(Exec)
    void HUDTestTeamHealth(int32 InMemberId, float InCurrent, float InMax = 100.0f);

    // 0 = Alive, 1 = Downed, 2 = BeingRevived, 3 = Dead
    UFUNCTION(Exec)
    void HUDTestTeamState(int32 InMemberId, int32 InState);

    // 다운 중 출혈 남은 비율 / 구출 중 진행 비율 (0~1)
    UFUNCTION(Exec)
    void HUDTestTeamProgress(int32 InMemberId, float InProgress);

    // 더미 팀원 3명(1~3번)을 한 번에 채움
    UFUNCTION(Exec)
    void HUDTestTeamFill();

    UFUNCTION(Exec)
    void HUDTestTeamClear();
#pragma endregion

#pragma region Test Commands for BossHealthBarWidget
    // ---- 보스 체력바 테스트 ----
    // 더미 값으로 바 표시 (실제 바인딩은 해제). 예: HUDTestBossShow Golem
    UFUNCTION(Exec)
    void HUDTestBossShow(const FString& InName);

    UFUNCTION(Exec)
    void HUDTestBossHide();

    UFUNCTION(Exec)
    void HUDTestBossHealth(float InCurrent, float InMax = 1000.0f);

    UFUNCTION(Exec)
    void HUDTestBossPhase(int32 InPhaseNumber);

    UFUNCTION(Exec)
    void HUDTestBossWeakPoint(bool bInExposed);

    // 내 폰을 뺀 가장 가까운 AHBCharacterBase의 HealthComponent에 실제로 바인딩 (델리게이트 경로 확인용)
    UFUNCTION(Exec)
    void HUDTestBossBindNearest();
#pragma endregion

#pragma region Test Commands for AttackTelegraph
    // ---- 공격 예고 테스트 ----
    // 거리는 cm, 시간은 초. 방향은 바라보는 쪽이고, 위치는 내 폰에서 앞·오른쪽으로 옮길 수 있다 (음수는 뒤·왼쪽)

    // 원: 반지름, 시간, 앞, 오른쪽. 예: HUDTestTelegraphCircle 300 2 600 0
    UFUNCTION(Exec)
    void HUDTestTelegraphCircle(float InRadius = 500.0f, float InDuration = 1.0f, float InForward = 0.0f, float InRight = 0.0f);

    // 부채꼴: 바깥 반지름, 안쪽 반지름(0이면 꽉 찬 부채꼴), 중심각, 시간, 앞, 오른쪽. 예: HUDTestTelegraphCone 800 300 120 2
    UFUNCTION(Exec)
    void HUDTestTelegraphCone(float InOuterRadius = 800.0f, float InInnerRadius = 200.0f, float InConeAngle = 90.0f, float InDuration = 1.0f, float InForward = 0.0f, float InRight = 0.0f);

    // 사각형: 가로(좌우 폭), 세로(앞으로 뻗는 길이), 시간, 앞, 오른쪽. 예: HUDTestTelegraphRect 300 1000 2
    UFUNCTION(Exec)
    void HUDTestTelegraphRect(float InWidth = 200.0f, float InLength = 800.0f, float InDuration = 1.0f, float InForward = 0.0f, float InRight = 0.0f);

    UFUNCTION(Exec)
    void HUDTestTelegraphClear();
#pragma endregion

#pragma region Test Commands for LoadingScreen
    // ---- 로딩 화면 테스트 ----
    // 맵 이동 없이 로딩 화면만 띄움. 예: HUDTestLoading 5 L_Arena_01
    UFUNCTION(Exec)
    void HUDTestLoading(float InSeconds = 3.0f, FName InMapName = NAME_None);
#pragma endregion

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    // 생성할 메인 HUD 위젯 클래스 (WBP_MainHUD 지정)
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
    TSubclassOf<UMainHUDWidget> MainHUDWidgetClass;

    // 공격 예고 표시 액터 클래스 (BP_AttackTelegraph 지정)
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
    TSubclassOf<AAttackTelegraphActor> AttackTelegraphClass;

private:
    void CreateMainHUDWidget();
    UTeamStatusWidget* GetTeamStatusPanel() const;

    // ---- 로컬 플레이어 폰 체력 바인딩 ----
    // 폰 변경 감지 시작 + 현재 폰에 바로 바인딩
    void StartObservingPawn();
    void StopObservingPawn();

    // 소유 컨트롤러의 폰이 바뀜 (서버·클라이언트 모두 호출됨)
    UFUNCTION()
    void HandlePossessedPawnChanged(APawn* InOldPawn, APawn* InNewPawn);

    // 새 폰의 HealthComponent에 바인딩 (이전 바인딩은 해제). AHBCharacterBase가 아니면 바인딩하지 않는다
    void BindHealthToPawn(APawn* InPawn);
    void UnbindHealth();

    UFUNCTION()
    void HandleHealthChanged(float InCurrentHP, float InMaxHP);

    // 현재 바인딩된 체력 컴포넌트 (폰 파괴 시 자동으로 무효화)
    TWeakObjectPtr<UHBHealthComponent> BoundHealthComponent;

    // ---- 보스 체력 바인딩 ----
    UBossHealthBarWidget* GetBossHealthPanel() const;

    // 러시 단계 변경 감지 (보스 단계가 끝나면 보스 바인딩 해제). GameState가 AHBGameState가 아니면 생략
    void StartObservingRushPhase();
    void StopObservingRushPhase();

    UFUNCTION()
    void HandleRushPhaseChanged(EHBRushPhase InNewPhase);

    UFUNCTION()
    void HandleBossHealthChanged(float InCurrentHP, float InMaxHP);

    // 바인딩된 보스 액터가 파괴되면 바를 숨김
    UFUNCTION()
    void HandleBossDestroyed(AActor* InDestroyedActor);

    TWeakObjectPtr<UHBHealthComponent> BoundBossHealthComponent;

    // 테스트용. 내 폰의 위치와 바라보는 방향을 기준으로 예고를 띄운다
    void ShowTestTelegraph(FAttackTelegraphSpec InSpec, float InForward, float InRight);

    // 떠 있는 공격 예고 (끝난 것은 스스로 파괴되어 무효화됨)
    TArray<TWeakObjectPtr<AAttackTelegraphActor>> ActiveTelegraphs;

    UPROPERTY(Transient)
    TObjectPtr<UMainHUDWidget> MainHUDWidget;
};
