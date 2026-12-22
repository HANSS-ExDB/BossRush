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
#include "DrawDebugHelpers.h"
#include "HAL/IConsoleManager.h"
#include "Net/UnrealNetwork.h"
#include "Player/HBPlayerMovementComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogHBPlayer, Log, All);

namespace HBPlayer
{
	// DefaultEngine.ini의 Player가 사용할 WeaponTrace 채널.
	constexpr ECollisionChannel WeaponTraceChannel = ECC_GameTraceChannel2;
}

// Player 파트가 AimPoint를 테스트 하기 위한 Debug 코드
// PIE -> `(콘솔창) -> hb.Player.DrawAimPoint 1 (On) / 0 (Off)
#if ENABLE_DRAW_DEBUG
static TAutoConsoleVariable<bool> CVarDrawAimPoint(
	TEXT("hb.Player.DrawAimPoint"),
	false,
	TEXT("본인 캐릭터의 조준점을 구로 표시한다."));

static TAutoConsoleVariable<bool> CVarLogCamera(
	TEXT("hb.Player.LogCamera"),
	false,
	TEXT("본인 캐릭터의 스프링암 길이, 소켓 오프셋, FOV를 화면과 로그에 표시한다."));
#endif

AHBPlayerCharacter::AHBPlayerCharacter(const FObjectInitializer& ObjectInitializer)
	// 기본 이동 컴포넌트 대신 조준 이동(속도 배율, 이동 플래그)을 아는 UHBPlayerMovementComponent를 만든다.
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UHBPlayerMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	// Tick 함수를 만들었으니 이제부터는 Tick을 사용한다.
	PrimaryActorTick.bCanEverTick = true;
	// 다만, 캐릭터 생성 시 바로 Tick을 사용하지는 않는다. Tick 낭비 방지.
	// Tick을 사용하고 싶으면 SetActorTickEnabled(true)를 호출
	PrimaryActorTick.bStartWithTickEnabled = false;

	GetCapsuleComponent()->InitCapsuleSize(42.0f, 96.0f);

	// 동료가 카메라와 캐릭터 사이를 지나가도 카메라가 앞으로 튀지 않게 한다.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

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

void AHBPlayerCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UpdateCamera(DeltaSeconds);

#if ENABLE_DRAW_DEBUG
	if (CVarDrawAimPoint.GetValueOnGameThread())
	{
		DrawDebugSphere(GetWorld(), GetAimPoint(), 8.0f, 12, FColor::Red);
	}
#endif
}

void AHBPlayerCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION(AHBPlayerCharacter, bIsAiming, COND_SkipOwner);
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

	// 조준 (누르고 있는 동안)
	if (InputConfig->AimAction)
	{
		Input->BindAction(InputConfig->AimAction, ETriggerEvent::Started, this, &ThisClass::Input_AimStarted);
		Input->BindAction(InputConfig->AimAction, ETriggerEvent::Completed, this, &ThisClass::Input_AimCompleted);
		Input->BindAction(InputConfig->AimAction, ETriggerEvent::Canceled, this, &ThisClass::Input_AimCompleted);
	}
}

void AHBPlayerCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();

	// 카메라 보간은 본인 화면에서만 적용 -> Tick을 본인 화면에서만 활성화
	SetActorTickEnabled(true);

	// 조준 키를 누른 채로 다시 빙의되면 해제 입력이 오지 않을 수 있기 때문에 풀고 시작
	SetAiming(false);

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

void AHBPlayerCharacter::OnRep_IsAiming()
{
	// 조준 중에는 이동 방향 대신 카메라(컨트롤러) 방향을 바라본다.
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = !bIsAiming;		// 조준 O: 카메라 방향, 조준 X: 이동 방향
	Movement->bUseControllerDesiredRotation = bIsAiming;	// 즉시 전환되지 않고 부드럽게 회전이 된다.

	// bIsAiming 상태를 같은 머신 내에서 연결된 다른 함수 모든 곳으로 전달.
	OnAimStateChanged.Broadcast(bIsAiming);
}

void AHBPlayerCharacter::UpdateCamera(float DeltaSeconds)
{
	if (!PlayerStats)
	{
		return;
	}

	// SpringArm, SocketOffset, FOV, 보간 속도
	// ADS: 조준 O, Hip: 조준 X
	const float TargetArmLength = bIsAiming ? PlayerStats->ADSArmLength : PlayerStats->HipArmLength;
	const FVector TargetOffset = bIsAiming ? PlayerStats->ADSSocketOffset : PlayerStats->HipSocketOffset;
	const float TargetFOV = bIsAiming ? PlayerStats->ADSFOV : PlayerStats->HipFOV;
	const float InterpSpeed = PlayerStats->CameraInterpSpeed;

	SpringArm->TargetArmLength = FMath::FInterpTo(SpringArm->TargetArmLength, TargetArmLength, DeltaSeconds, InterpSpeed);
	SpringArm->SocketOffset = FMath::VInterpTo(SpringArm->SocketOffset, TargetOffset, DeltaSeconds, InterpSpeed);
	FollowCamera->SetFieldOfView(FMath::FInterpTo(FollowCamera->FieldOfView, TargetFOV, DeltaSeconds, InterpSpeed));

	// SpringArm, SocketOffset, FOV값 로그로 확인
#if ENABLE_DRAW_DEBUG
	if (CVarLogCamera.GetValueOnGameThread())
	{
		// PIE에서는 모든 창이 GEngine 하나를 같이 쓰므로, 어느 창의 값인지 앞에 붙인다.
		const TCHAR* NetLabel = (GetNetMode() == NM_Client) ? TEXT("Client") : TEXT("Server");

		const FString Msg = FString::Printf(TEXT("[Camera][%s] Aim=%d Arm=%.1f/%.1f Offset=%s/%s FOV=%.1f/%.1f"),
			NetLabel,
			bIsAiming,
			SpringArm->TargetArmLength, TargetArmLength,
			*SpringArm->SocketOffset.ToCompactString(), *TargetOffset.ToCompactString(),
			FollowCamera->FieldOfView, TargetFOV);

		// 화면: 캐릭터마다 다른 키를 써서 매 프레임 자기 줄만 덮어쓴다.
		// 같은 키를 쓰면 서버·클라이언트 창이 서로의 메시지를 덮어써 마지막에 Tick한 쪽(클라이언트)만 보인다.
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(static_cast<int32>(GetUniqueID()), 0.0f, FColor::Cyan, Msg);
		}

		// 로그 파일: 목표값에 다가가는 중일 때만 남긴다. 다 도착하면 멈춘다.
		if (!FMath::IsNearlyEqual(SpringArm->TargetArmLength, TargetArmLength, 0.5f)
			|| !FMath::IsNearlyEqual(FollowCamera->FieldOfView, TargetFOV, 0.1f))
		{
			UE_LOG(LogHBPlayer, Log, TEXT("%s"), *Msg);
		}
	}
#endif
}

FVector AHBPlayerCharacter::GetAimPoint() const
{
	const float TraceDistance = PlayerStats ? PlayerStats->CrosshairTraceDistance : 10000.0f;

	const APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (!PlayerController || !IsLocallyControlled())
	{
		// 다른 머신에는 이 플레이어 카메라에 대한 정보가 없다. 따라서 시선 방향으로 어림한 값만 준다.
		// GetPawnViewLocation(): 현재 폰의 눈 위치
		// GetBaseAimRotation(): 폰이 바라보는 회전값
		// -> .Vector(): 단위벡터로 변경
		// 따라서 이 연산의 결과값은 캐릭터가 조준하고 있는 끝 지점
		return GetPawnViewLocation() + GetBaseAimRotation().Vector() * TraceDistance;
	}

	FVector ViewLocation;		// 카메라 위치
	FRotator ViewRotation;
	PlayerController->GetPlayerViewPoint(ViewLocation, ViewRotation);
	const FVector ViewDirection = ViewRotation.Vector();		// 바라보는 방향 단위벡터로 변경

	// 카메라가 캐릭터 뒤에 있으므로, 카메라와 캐릭터 사이의 물체에 맞지 않게 캐릭터 위치부터 쏜다.
	// GetActorLocation() - ViewLocation: 캐릭터 위치 벡터 - 카메라 위치 벡터 -> 카메라에서 캐릭터로 가는 벡터
	// 어떤 벡터 dot 단위 벡터 -> 어떤 벡터가 그 방향으로 얼마나 뻗어 있는지 투영 길이
	const double DistanceToCharacter = FMath::Max(0.0, FVector::DotProduct(GetActorLocation() - ViewLocation, ViewDirection));
	const FVector TraceStart = ViewLocation + ViewDirection * DistanceToCharacter;
	const FVector TraceEnd = ViewLocation + ViewDirection * TraceDistance;

	FHitResult Hit;
	// Trace 이름: HBAimPoint
	// 충돌 검사 타입(false: 단순): 단순 충돌은 볼록 도형. true는 메시의 삼각형으로 정밀하게 검사.
	// 무시할 액터: 자기 자신은 충돌 무시
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(HBAimPoint), false, this);
	const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, HBPlayer::WeaponTraceChannel, Params);

	return bHit ? Hit.ImpactPoint : TraceEnd;
}


void AHBPlayerCharacter::ApplyPlayerStats()
{
	// 서버, 클라이언트 모두 같은 이동속도로 적용.
	GetCharacterMovement()->MaxWalkSpeed = PlayerStats->WalkSpeed;

	// 조준 시 이동속도 배율 적용
	if (UHBPlayerMovementComponent* Movement = Cast<UHBPlayerMovementComponent>(GetCharacterMovement()))
	{
		Movement->AimSpeedMultiplier = PlayerStats->ADSSpeedMultiplier;
	}

	// 기본 시점 카메라 값.
	SpringArm->TargetArmLength = PlayerStats->HipArmLength;
	SpringArm->SocketOffset = PlayerStats->HipSocketOffset;
	FollowCamera->SetFieldOfView(PlayerStats->HipFOV);
}

void AHBPlayerCharacter::SetAiming(bool bNewIsAiming)
{
	// 본인 화면에서만 이동 컴포넌트에 알린다. 이 값이 이동 플래그로 서버에 간다.
	if (IsLocallyControlled())
	{
		if (UHBPlayerMovementComponent* Movement = Cast<UHBPlayerMovementComponent>(GetCharacterMovement()))
		{
			Movement->SetWantsToAim(bNewIsAiming);
		}
	}

	// 상태가 같으면 굳이 전환할 이유가 없음
	// 조준하고 있는데 조준하고 싶다..?
	if (bIsAiming == bNewIsAiming)
	{
		return;
	}

	// 만약 이 코드가 서버에서 실행되면 엔진이 다른 클라이언트에게 복제해줌.
	// 그러나, 클라이언트가 이 코드를 실행하면 해당 클라이언트만 변수 값이 바뀜.
	bIsAiming = bNewIsAiming;

	// 조준 상태가 바뀌었으니, 조준 상태에 맞는 동작을 수행한다.
	OnRep_IsAiming();

	// 서버에 따로 RPC를 보내지 않는다. 위에서 넣은 WantsToAim이 이동 플래그(FLAG_Custom_0)로 서버에 가고,
	// 서버의 UpdateFromCompressedFlags가 이 함수를 불러 bIsAiming을 바꾼다. 그 값이 다른 클라이언트에 복제된다.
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

void AHBPlayerCharacter::Input_AimStarted()
{
	SetAiming(true);
}

void AHBPlayerCharacter::Input_AimCompleted()
{
	SetAiming(false);
}
