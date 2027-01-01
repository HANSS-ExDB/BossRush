// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Types/HBRushTypes.h"
#include "UI/Widgets/ItemSlotWidget.h"
#include "HUDManager.generated.h"

class AGameStateBase;
class AHBGameState;
class AHBBossCharacter;
class UMainHUDWidget;
class UHUDRootWidget;
class UHBScreenWidget;
class UTeamStatusWidget;
class UBossHealthBarWidget;
class UHBHealthComponent;
class UHBWeaponComponent;
class AHBPlayerCharacter;
class APawn;

/*
로컬 플레이어의 메인 HUD를 소유하는 HUD 클래스.
BeginPlay에서 UHUDRootWidget을 생성해 뷰포트에 추가하고, EndPlay에서 제거한다.
(HUDRootWidgetClass가 비어 있으면 전투 HUD인 UMainHUDWidget만 직접 띄운다. 이때 결과 화면은 나오지 않는다.)
소유 컨트롤러의 폰이 바뀔 때마다 그 폰에 다시 바인딩한다. 이전 폰의 바인딩은 해제한다.
- 체력: AHBCharacterBase의 HealthComponent (OnHealthChanged)
- 탄약: 폰의 UHBWeaponComponent (OnAmmoChanged)
- 조준: AHBPlayerCharacter (OnAimStateChanged)
- 상호작용 안내: AHBPlayerCharacter (OnInteractTargetChanged)
보스 체력바는 AHBGameState의 현재 보스(OnCurrentBossChanged)를 따라 바인딩·해제한다.
러시 단계(OnRushPhaseChanged)가 Result가 되면 결과 화면을 열고, 화면에 맞춰 커서와 입력 모드를 바꾼다.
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
    // 평소에는 AHBGameState::OnCurrentBossChanged 핸들러가 부른다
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

    // 상호작용 안내 문구. 예: HUDTestInteract E 보상 상자 열기
    UFUNCTION(Exec)
    void HUDTestInteract(const FString& InKey, const FString& InText);

    UFUNCTION(Exec)
    void HUDTestInteractHide();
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

#pragma region Test Commands for ResultScreen
    // ---- 결과 화면 테스트 ----
    // 러시를 끝내지 않고 결과 화면만 띄움. 예: HUDTestResult 1 1294 2 (성공), HUDTestResult 0 788 1 (실패)
    UFUNCTION(Exec)
    void HUDTestResult(bool bInCleared = true, float InSeconds = 1294.0f, int32 InBossCount = 2);

    UFUNCTION(Exec)
    void HUDTestResultClose();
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

    // 생성할 최상위 위젯 클래스 (WBP_HUDRoot 지정). 지정하면 MainHUDWidgetClass 대신 이 안의 CombatLayer를 쓴다
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
    TSubclassOf<UHUDRootWidget> HUDRootWidgetClass;

    // TEMP(Draft): 결과 화면에 보여 줄 예시 보상. 실제 보상이 클라이언트로 전달되면 지운다
    UPROPERTY(EditDefaultsOnly, Category = "UI|Result")
    TArray<FItemSlotViewData> PreviewRewards;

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

    // 체력·탄약·조준·상호작용 안내를 새 폰에 한 번에 다시 바인딩
    void BindToPawn(APawn* InPawn);
    void UnbindFromPawn();

    // ---- 로컬 플레이어 탄약 바인딩 ----
    // 폰의 UHBWeaponComponent에 바인딩 (이전 바인딩은 해제). 무기 컴포넌트가 없으면 바인딩하지 않는다
    void BindWeaponToPawn(APawn* InPawn);
    void UnbindWeapon();

    UFUNCTION()
    void HandleAmmoChanged(int32 InCurrentAmmo, int32 InReserveAmmo);

    TWeakObjectPtr<UHBWeaponComponent> BoundWeaponComponent;

    // ---- 로컬 플레이어 조준 바인딩 ----
    // 폰이 AHBPlayerCharacter면 OnAimStateChanged에 바인딩 (이전 바인딩은 해제)
    void BindAimToPawn(APawn* InPawn);
    void UnbindAim();

    UFUNCTION()
    void HandleAimStateChanged(bool bInIsAiming);

    TWeakObjectPtr<AHBPlayerCharacter> BoundAimCharacter;

    // ---- 상호작용 안내 문구 바인딩 ----
    // 폰이 AHBPlayerCharacter면 OnInteractTargetChanged에 바인딩 (이전 바인딩은 해제하고 문구를 숨김)
    void BindInteractToPawn(APawn* InPawn);
    void UnbindInteract();

    // 대상이 바뀜. 대상이 있으면 키와 문구를 읽어 표시하고, nullptr이면 숨긴다
    UFUNCTION()
    void HandleInteractTargetChanged(AActor* InNewTarget);

    TWeakObjectPtr<AHBPlayerCharacter> BoundInteractCharacter;

    // ---- 보스 체력 바인딩 ----
    UBossHealthBarWidget* GetBossHealthPanel() const;

    // 현재 보스 변경 감지 (AHBGameState::OnCurrentBossChanged). GameState가 아직 없으면 생길 때 시작한다.
    // GameState가 AHBGameState가 아니면 생략 (테스트 맵에서는 HUDTestBoss* 명령으로만 확인)
    void StartObservingGameState();
    void StopObservingGameState();

    // World의 GameState가 설정됨 (HUD가 GameState보다 먼저 생긴 클라이언트용)
    void HandleGameStateSet(AGameStateBase* InGameState);
    void BindToGameState(AHBGameState* InGameState);

    // ---- 러시 단계와 결과 화면 ----
    // 러시 단계가 바뀜 (모든 머신). 첫 보스전 시작 시각을 기억하고, Result면 결과 화면을 연다
    UFUNCTION()
    void HandleRushPhaseChanged(EHBRushPhase InNewPhase);

    void ShowResultScreen(bool bInCleared, float InElapsedSeconds, int32 InDefeatedBossCount);
    void CloseResultScreen();

    // 열린 화면에 맞춰 마우스 커서와 입력 모드를 바꾼다 (nullptr이면 게임 입력으로 되돌림)
    void HandleOpenScreenChanged(UHBScreenWidget* InScreen);

    // 첫 보스전이 시작된 서버 시각. GameState에 러시 시작 시각이 없어 여기서 잰다. 모르면 음수
    float RushStartServerTime = -1.0f;

    // 현재 보스가 바뀜 (모든 머신). 보스면 체력바 바인딩, nullptr면 해제
    UFUNCTION()
    void HandleCurrentBossChanged(AHBBossCharacter* InNewBoss);

    // 보스 데이터의 DisplayName. 비어 있으면 액터 이름
    static FText GetBossDisplayName(const AHBBossCharacter* InBoss);

    // ---- 보스 약점 노출 바인딩 ----
    // 보스의 OnWeakPointExposedChanged에 바인딩하고 현재 노출 상태(State.Boss.WeakPointExposed)로 한 번 맞춘다
    void BindBossWeakPoint(AHBBossCharacter* InBoss);
    void UnbindBossWeakPoint();

    UFUNCTION()
    void HandleBossWeakPointExposedChanged(bool bInExposed);

    TWeakObjectPtr<AHBBossCharacter> BoundWeakPointBoss;

    TWeakObjectPtr<AHBGameState> BoundGameState;
    FDelegateHandle GameStateSetHandle;

    UFUNCTION()
    void HandleBossHealthChanged(float InCurrentHP, float InMaxHP);

    // 바인딩된 보스 액터가 파괴되면 바를 숨김
    UFUNCTION()
    void HandleBossDestroyed(AActor* InDestroyedActor);

    TWeakObjectPtr<UHBHealthComponent> BoundBossHealthComponent;

    UPROPERTY(Transient)
    TObjectPtr<UMainHUDWidget> MainHUDWidget;

    UPROPERTY(Transient)
    TObjectPtr<UHUDRootWidget> HUDRootWidget;
};
