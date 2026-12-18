// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Core/HBCharacterBase.h"
#include "HBPlayerCharacter.generated.h"

// 클래스 선언
class UCameraComponent;			// 카메라
class USpringArmComponent;		// 스프링암
class UHBPlayerInputConfig;		// 플레이어 입력
class UHBPlayerStatsDataAsset;	// 플레이어 스탯 데이터 에셋
struct FInputActionValue;		// 입력 액션 값

/**
 * 
 */
UCLASS()
class BOSSRUSH_API AHBPlayerCharacter : public AHBCharacterBase
{
	GENERATED_BODY()

public:
	AHBPlayerCharacter();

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

private:
	// PlayerStats의 이동 속도, 기본 시점 카메라 값을 컴포넌트에 넣는다.
	void ApplyPlayerStats();

	void Input_Move(const FInputActionValue& Value);
	void Input_Look(const FInputActionValue& Value);
	void Input_JumpStarted();
	void Input_JumpCompleted();
};
