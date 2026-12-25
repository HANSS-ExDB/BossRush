// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Core/HBCharacterBase.h"
#include "Interfaces/HBAimProvider.h"
#include "HBPlayerCharacter.generated.h"

// 클래스 선언
class UCameraComponent;			// 카메라
class USpringArmComponent;		// 스프링암
class UHBPlayerInputConfig;		// 플레이어 입력
class UHBPlayerStatsDataAsset;	// 플레이어 스탯 데이터 에셋
struct FInputActionValue;		// 입력 액션 값

// 조준 상태가 바뀔 때 Broadcast (UI 바인딩, 모든 머신)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAimStateChanged, bool, bIsAiming);

/**
 * 플레이어 캐릭터 (3인칭, 숄더뷰). 이동/시점/점프/조준/입력/카메라
 * 각 수치는 DA_Player_Default가 관리.
 */
UCLASS()
class BOSSRUSH_API AHBPlayerCharacter : public AHBCharacterBase, public IHBAimProvider
{
	GENERATED_BODY()

private:
	// 서버에서 이동 플래그로 SetAiming 함수 호출로 조준 상태를 바꾸기 위해 friend 선언
	friend class UHBPlayerMovementComponent;

public:
	// 이동 컴포넌트를 UHBPlayerMovementComponent로 바꾸기 위해 ObjectInitializer를 받는다.
	AHBPlayerCharacter(const FObjectInitializer& ObjectInitializer);

	// 카메라 보간을 위한 Tick
	virtual void Tick(float DeltaSeconds) override;
	// Server->Client 변수 복제 규칙을 엔진에 등록하는 함수
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// IHBAimProvider
	UFUNCTION(BlueprintPure, Category = "Aim")
	virtual bool IsAiming() const override { return bIsAiming; }

	// IHBAimProvider. 카메라 화면 중앙이 가리키는 지점 (본인 클라이언트에서만 실제 카메라 기준)
	UFUNCTION(BlueprintPure, Category = "Aim")
	virtual FVector GetAimPoint() const override;

	// IHBAimProvider. 한 발의 반동을 쌓아 둔다. 실제 시점 이동과 회복은 UpdateRecoil이 나눠서 한다.
	UFUNCTION(BlueprintCallable, Category = "Aim")
	virtual void AddRecoil(float Pitch, float Yaw, float RecoverySpeed) override;

	//
	UPROPERTY(BlueprintAssignable, Category = "Aim")
	FOnAimStateChanged OnAimStateChanged;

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

	// 조준 상태
	UPROPERTY(ReplicatedUsing = OnRep_IsAiming, VisibleInstanceOnly, BlueprintReadOnly, Category = "Aim")
	bool bIsAiming = false;

	// bIsAiming이 Replicated된 후 호출되는 함수
	UFUNCTION()
	void OnRep_IsAiming();

private:
	// PlayerStats의 이동 속도, 기본 시점 카메라 값을 컴포넌트에 넣는다.
	void ApplyPlayerStats();

	// 조준 상태 변경. 본인 클라이언트에서는 이동 컴포넌트에도 알려, 그 값이 이동 플래그로 서버에 간다.
	// 서버에서는 UHBPlayerMovementComponent::UpdateFromCompressedFlags가 이 함수를 부른다.
	void SetAiming(bool bNewIsAiming);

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
	void Input_AimStarted();
	void Input_AimCompleted();
};
