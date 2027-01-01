// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Core/HBCharacterBase.h"
#include "InputCoreTypes.h"
#include "Interfaces/HBAimProvider.h"
#include "HBPlayerCharacter.generated.h"

// 클래스 선언
class IHBWeaponHandler;			// 무기 조작 (Combat의 무기 컴포넌트가 구현)
class UAnimMontage;				// 몽타주
class UCameraComponent;			// 카메라
class USpringArmComponent;		// 스프링암
class UHBPlayerInputConfig;		// 플레이어 입력
class UHBPlayerStatsDataAsset;	// 플레이어 스탯 데이터 에셋
struct FInputActionValue;		// 입력 액션 값

// 조준 상태가 바뀔 때 Broadcast (UI 바인딩, 모든 머신)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAimStateChanged, bool, bIsAiming);

// 상호작용 대상이 바뀔 때 Broadcast (UI 바인딩, 본인 화면에서만). 대상이 없어지면 nullptr.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInteractTargetChanged, AActor*, NewTarget);

/**
 * 플레이어 캐릭터 (3인칭, 숄더뷰). 이동/시점/점프/질주/조준/입력/카메라
 * 각 수치는 DA_Player_Default가 관리.
 */
UCLASS()
class BOSSRUSH_API AHBPlayerCharacter : public AHBCharacterBase, public IHBAimProvider
{
	GENERATED_BODY()

private:
	// 서버에서 이동 플래그로 SetAiming, SetFireStance, SetSprinting을, 본인 화면에서 UpdateSprint를 호출하기 위해 friend 선언
	friend class UHBPlayerMovementComponent;

public:
	// 이동 컴포넌트를 UHBPlayerMovementComponent로 바꾸기 위해 ObjectInitializer를 받는다.
	AHBPlayerCharacter(const FObjectInitializer& ObjectInitializer);

	// 카메라 보간을 위한 Tick
	virtual void Tick(float DeltaSeconds) override;

	// IHBAimProvider. 조준 상태는 상태 태그 State.Player.Aiming이다.
	// 본인 클라이언트에서는 서버보다 먼저 반영된 본인 입력(이동 컴포넌트의 WantsToAim)을 돌려준다.
	UFUNCTION(BlueprintPure, Category = "Aim")
	virtual bool IsAiming() const override;

	// 사격 자세인지 (사격 키를 누르는 중 + 뗀 뒤 FireStanceHoldTime 동안). 상태 태그 State.Player.FireStance.
	// 실제로 총알이 나갔는지와는 다르다. IsAiming처럼 본인 클라이언트에서는 본인 입력이 기준이다.
	UFUNCTION(BlueprintPure, Category = "Aim")
	bool IsInFireStance() const;

	// 질주 중인지. 상태 태그 State.Player.Sprinting. 키만 누르고 멈춰 있으면 false.
	// IsAiming처럼 본인 클라이언트에서는 본인 입력이 기준이다.
	UFUNCTION(BlueprintPure, Category = "Movement")
	bool IsSprinting() const;

	// 다운 상태인지. 상태 태그 State.Player.Downed (Core가 서버에서 켜고 끈다).
	UFUNCTION(BlueprintPure, Category = "State")
	bool IsDowned() const;

	// 동료를 소생하는 중인지. 상태 태그 State.Player.Reviving (Core가 서버에서 켜고 끈다).
	UFUNCTION(BlueprintPure, Category = "State")
	bool IsReviving() const;

	// 지금 상호작용할 수 있는 대상 (IHBInteractable 구현 액터). 없으면 nullptr. 본인 화면에서만 값이 있다.
	UFUNCTION(BlueprintPure, Category = "Interact")
	AActor* GetInteractTarget() const { return InteractTarget.Get(); }

	// 지금 상호작용에 연결된 키 (안내 문구 표시용). 연결된 키가 없거나 본인 화면이 아니면 빈 키(IsValid가 false).
	UFUNCTION(BlueprintPure, Category = "Interact")
	FKey GetInteractKey() const;

	// IHBAimProvider. 카메라 화면 중앙이 가리키는 지점 (본인 클라이언트에서만 실제 카메라 기준)
	UFUNCTION(BlueprintPure, Category = "Aim")
	virtual FVector GetAimPoint() const override;

	// IHBAimProvider. 한 발의 반동을 쌓아 둔다. 실제 시점 이동과 회복은 UpdateRecoil이 나눠서 한다.
	UFUNCTION(BlueprintCallable, Category = "Aim")
	virtual void AddRecoil(float Pitch, float Yaw, float RecoverySpeed) override;

	//
	UPROPERTY(BlueprintAssignable, Category = "Aim")
	FOnAimStateChanged OnAimStateChanged;

	// 바인딩하기 전에 이미 잡힌 대상은 방송되지 않으므로, 바인딩한 뒤 GetInteractTarget()으로 한 번 읽는다.
	UPROPERTY(BlueprintAssignable, Category = "Interact")
	FOnInteractTargetChanged OnInteractTargetChanged;

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	// 본인 클라이언트에서만 호출된다. 리스폰 or 맵 이동 뒤에도 다시 호출된다
	virtual void PawnClientRestart() override;

	// 스프링 암
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USpringArmComponent> SpringArm;

	// 캐릭터 기본 시점(조준X) 카메라
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	// DA_Player_Default 에셋
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Data")
	TObjectPtr<UHBPlayerStatsDataAsset> PlayerStats;

	// DA_PlayerInput 에셋
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Data")
	TObjectPtr<UHBPlayerInputConfig> InputConfig;

	// 재장전 상체 동작. 재장전 태그가 켜지면 재생하고 꺼지면 멈춘다. AM_Player_Rifle_Reload
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Animation")
	TObjectPtr<UAnimMontage> ReloadMontage;

	// AHBCharacterBase. 상태 태그가 켜지거나 꺼질 때 (서버의 SetStateTag, 클라이언트의 복제 모두)
	virtual void OnStateTagChanged(FGameplayTag Tag, bool bEnabled) override;

	// 다운·소생 중에는 점프할 수 없다. 본인 화면과 서버 양쪽에서 불린다.
	virtual bool CanJumpInternal_Implementation() const override;

private:
	// PlayerStats의 이동 속도, 기본 시점 카메라 값을 컴포넌트에 넣는다.
	void ApplyPlayerStats();

	// 조준 상태 변경. 본인 클라이언트에서는 이동 컴포넌트에도 알려, 그 값이 이동 플래그로 서버에 간다.
	// 서버에서는 UHBPlayerMovementComponent::UpdateFromCompressedFlags가 이 함수를 부른다.
	void SetAiming(bool bNewIsAiming);

	// 조준 상태에 맞게 몸 방향을 바꾸고 OnAimStateChanged를 방송한다.
	void ApplyAimState(bool bAiming);

	// 사격 자세 변경. SetAiming과 같은 구조로, 이동 플래그(FLAG_Custom_2)로 서버에 간다.
	void SetFireStance(bool bNewInFireStance);

	// 사격 키를 뗀 뒤 유지 시간이 지나면 사격 자세를 끝낸다 (본인 화면의 타이머).
	void EndFireStance();

	// 질주 변경. SetAiming과 같은 구조로, 이동 플래그(FLAG_Custom_1)로 서버에 간다.
	void SetSprinting(bool bNewIsSprinting);

	// 질주 요청(bSprintRequested)과 조건을 보고 실제 질주 여부를 정한다. 본인 화면에서 이동 컴포넌트가 매 이동 직전에 부른다.
	void UpdateSprint();

	// 질주를 멈추고 요청도 지운다. 키를 계속 누르고 있어도 다시 켜지지 않고, 다시 눌러야 한다.
	void StopSprint();

	// 조준 중이거나 사격 자세면 몸이 카메라 방향을, 아니면 이동 방향을 보게 한다.
	void UpdateFacingMode();

	// 조준·사격·재장전·점프를 할 수 있는 상태인지. 다운됐거나 동료를 소생하는 중이면 false.
	bool CanAct() const;

	// 다운되거나 소생을 시작할 때, 하고 있던 조준·사격·질주·점프를 모두 멈춘다.
	void StopAllActions();

	// 손에 든 무기의 메시를 보이거나 숨긴다. 소생하는 동작은 빈손이라 그동안 숨긴다.
	// 화면 표시만 바꾸며 복제하지 않는다. 태그가 모든 화면에 복제되므로 각 화면에서 따로 부른다.
	void SetHeldWeaponVisible(bool bVisible);

	// 이동과 점프 입력을 받아도 되는지. 소생 중이거나 엎드리기·일어나기 같은 전신 동작 중이면 false.
	// 본인 화면의 입력에만 쓴다. 서버의 판정에는 쓰지 않는다.
	bool CanMoveByInput() const;

	// 지금 조준을 시작하거나 유지해도 되는지. 조준 가능 조건은 이 함수 한 곳에서만 판단한다.
	bool CanAim() const;

	// 지금 질주를 요청하거나 유지해도 되는지. 행동 조건(다운·소생·조준·사격·재장전)은 이 함수에서만 판단한다.
	// 이동 입력과 땅 조건은 UpdateSprint가 따로 본다. 거짓이어도 요청은 남아, 다시 움직이거나 착지하면 질주한다.
	bool CanSprint() const;

	// 재장전 중에도 조준을 유지할 수 있는지. 기준은 "재장전하면 조준 해제"라 지금은 항상 false.
	// 나중에 업그레이드·모드로 조준 유지를 넣을 때 이 함수만 바꾼다.
	bool CanAimWhileReloading() const;

	// 재장전 중인지. 상태 태그 State.Player.Reloading (Combat이 서버에서 켜고 끈다).
	bool IsReloading() const;

	// 재장전 태그가 켜지거나 꺼졌을 때. 조준과 질주를 풀고 재장전 동작을 재생하거나 멈춘다.
	void HandleReloadingChanged(bool bReloading);

	// 캐릭터에 붙은 무기 컴포넌트를 인터페이스로 찾는다. 없으면 nullptr.
	// Combat 헤더를 직접 include하지 않기 위해 인터페이스로만 부른다.
	IHBWeaponHandler* GetWeaponHandler() const;

	// Spring Arm, Offset, FOV값을 조준 상태에 맞는 값으로 보간한다.
	void UpdateCamera(float DeltaSeconds);

	// 쌓인 반동을 시점에 나눠 더하고, 올라간 만큼 되돌린다. 본인 화면의 Tick에서만 부른다.
	void UpdateRecoil(float DeltaSeconds);

	// 남은 반동과 회복량을 지운다.
	void ResetRecoil();

	// 반동 값. X: Pitch(위 +), Y: Yaw(오른쪽 +), 단위: 도
	FVector2D PendingRecoil = FVector2D::ZeroVector;		// 아직 시점에 더하지 않은 양
	FVector2D RecoverableRecoil = FVector2D::ZeroVector;	// 시점에 더했고 앞으로 되돌릴 양
	float RecoilRecoverySpeed = 0.0f;

	// 지난 UpdateRecoil이 끝났을 때의 시점. 그 뒤로 플레이어가 마우스로 움직인 양을 구한다.
	FRotator LastRecoilControlRotation = FRotator::ZeroRotator;

	void Input_Move(const FInputActionValue& Value);
	void Input_Look(const FInputActionValue& Value);
	void Input_JumpStarted();
	void Input_JumpCompleted();
	void Input_SprintStarted();
	void Input_SprintCompleted();
	void Input_AimStarted();
	void Input_AimCompleted();
	void Input_ReloadStarted();
	void Input_FireStarted();
	void Input_FireCompleted();
	void Input_InteractStarted();
	void Input_InteractCompleted();

	// 대상을 다시 찾아 InteractTarget에 넣고, 바뀌었으면 OnInteractTargetChanged를 방송한다. 본인 화면에서 InteractSearchInterval마다 부른다.
	void UpdateInteractTarget();

	// 상호작용 거리 안, 화면 안, 벽에 가리지 않은 대상 중 화면 중앙에 가장 가까운 것. 없으면 nullptr.
	AActor* FindInteractTarget() const;

	// 마지막으로 찾은 대상. 대상이 먼저 제거될 수 있어 약한 참조로 둔다.
	TWeakObjectPtr<AActor> InteractTarget;
	FTimerHandle InteractSearchTimerHandle;

	// 플레이어가 질주하고 싶은지 (본인 화면에서만 쓴다). 실제 질주 여부는 UpdateSprint가 정한다.
	// 입력 함수는 이 값만 바꾼다. 토글 방식을 넣을 때는 Input_SprintStarted, Input_SprintCompleted만 고치면 된다.
	bool bSprintRequested = false;

	// 사격 자세 유지 시간 타이머
	FTimerHandle FireStanceTimerHandle;
};
