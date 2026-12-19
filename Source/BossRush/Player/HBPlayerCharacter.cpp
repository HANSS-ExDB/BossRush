// Fill out your copyright notice in the Description page of Project Settings.


#include "Player/HBPlayerCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Core/HBHealthComponent.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputActionValue.h"
#include "Player/HBPlayerInputConfig.h"
#include "Player/HBPlayerStatsDataAsset.h"

DEFINE_LOG_CATEGORY_STATIC(LogHBPlayer, Log, All);

AHBPlayerCharacter::AHBPlayerCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	GetCapsuleComponent()->InitCapsuleSize(42.0f, 96.0f);

	// 캐릭터 회전은 컨트롤러를 따라가지 않는다. 카메라만 회전한다.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = true;					// 캐릭터는 이동방향을 따라 회전한다.
	Movement->RotationRate = FRotator(0.0f, 540.0f, 0.0f);		// 캐릭터 회전 속도

	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(GetRootComponent());
	SpringArm->bUsePawnControlRotation = true;					// 스프링암은 컨트롤러 회전을 따른다.

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);		// 스프링암 끝에 카메라를 붙인다.
	FollowCamera->bUsePawnControlRotation = false;				// 카메라는 컨트롤러 회전을 따르지 않는다. -> 스프링암만 회전.
}

void AHBPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (!PlayerStats)
	{
		UE_LOG(LogHBPlayer, Error, TEXT("%s: PlayerStats가 지정되지 않았습니다. BP_HBPlayerCharacter에서 DA_Player_Default를 지정하세요."), *GetName());
		return;
	}

	ApplyPlayerStats();

	// 체력은 서버에서만 관리. SetHealth가 OnRep을 직접 불러 화면 갱신
	if (HasAuthority() && HealthComponent)
	{
		HealthComponent->SetHealth(PlayerStats->MaxHP, PlayerStats->MaxHP);		// 체력 초기화
	}
}

void AHBPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Input || !InputConfig)
	{
		UE_LOG(LogHBPlayer, Error, TEXT("%s: EnhancedInputComponent 또는 InputConfig가 존재하지 않습니다."), *GetName());
		return;
	}

	/** InputConfig에 지정된 액션을 바인딩한다. **/
	// 이동
	if (InputConfig->MoveAction)
	{
		Input->BindAction(InputConfig->MoveAction, ETriggerEvent::Triggered, this, &ThisClass::Input_Move);
	}

	// 시점 회전
	if (InputConfig->LookAction)
	{
		Input->BindAction(InputConfig->LookAction, ETriggerEvent::Triggered, this, &ThisClass::Input_Look);
	}

	// 점프
	if (InputConfig->JumpAction)
	{
		Input->BindAction(InputConfig->JumpAction, ETriggerEvent::Started, this, &ThisClass::Input_JumpStarted);
		Input->BindAction(InputConfig->JumpAction, ETriggerEvent::Completed, this, &ThisClass::Input_JumpCompleted);
		Input->BindAction(InputConfig->JumpAction, ETriggerEvent::Canceled, this, &ThisClass::Input_JumpCompleted);
	}
}

void AHBPlayerCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();

	if (!InputConfig || !InputConfig->DefaultMappingContext)
	{
		UE_LOG(LogHBPlayer, Error, TEXT("%s: InputConfig 또는 DefaultMappingContext가 존재하지 않습니다."), *GetName());
		return;
	}

	// Pawn을 Client가 소유(Possess)한 뒤, MappingContext 추가
	if (const APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			// 다시 호출되어도 중복 추가되지 않게 제거 후 추가한다.
			Subsystem->RemoveMappingContext(InputConfig->DefaultMappingContext);
			Subsystem->AddMappingContext(InputConfig->DefaultMappingContext, 0);
		}
	}
}

void AHBPlayerCharacter::ApplyPlayerStats()
{
	// 서버, 클라이언트 모두 같은 이동속도로 적용.
	GetCharacterMovement()->MaxWalkSpeed = PlayerStats->WalkSpeed;

	// 기본 시점 카메라 값. 조준 시 값+보간은 추후 적용.
	SpringArm->TargetArmLength = PlayerStats->HipArmLength;
	SpringArm->SocketOffset = PlayerStats->HipSocketOffset;
	FollowCamera->SetFieldOfView(PlayerStats->HipFOV);
}

void AHBPlayerCharacter::Input_Move(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	if (!Controller || Axis.IsNearlyZero())
	{
		return;
	}

	// 카메라의 수평 방향을 기준으로 캐릭터를 이동시킨다.
	const FRotator YawRotation(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
	const FRotationMatrix YawMatrix(YawRotation);

	AddMovementInput(YawMatrix.GetUnitAxis(EAxis::X), Axis.Y);	// 전후 이동
	AddMovementInput(YawMatrix.GetUnitAxis(EAxis::Y), Axis.X);	// 좌우 이동
}

void AHBPlayerCharacter::Input_Look(const FInputActionValue& Value)
{
	// 상하 방향 부호는 IMC_Default의 Modifier -> Negate로 맞춘다.
	const FVector2D Axis = Value.Get<FVector2D>();
	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(Axis.Y);
}

void AHBPlayerCharacter::Input_JumpStarted()
{
	Jump();
}

void AHBPlayerCharacter::Input_JumpCompleted()
{
	StopJumping();
}
