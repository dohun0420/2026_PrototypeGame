// Copyright Epic Games, Inc. All Rights Reserved.

#include "MyProjectPrototypeCharacter.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "DefenseBarricade.h"
#include "EngineUtils.h"
#include "InputCoreTypes.h"
#include "DrawDebugHelpers.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "MyProjectPrototype.h"

#include "WeaponBase.h"
#include "GunWeapon.h"
#include "MeleeWeapon.h"

#include "MyProjectPrototypePlayerController.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"

void AMyProjectPrototypeCharacter::BeginPlay()
{
	Super::BeginPlay();
	CurrentHealth = MaxHealth;
	bIsDead = false;
	UpdateHealthDisplay();

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.Instigator = this;
	SpawnParams.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	PrimaryWeapon = GetWorld()->SpawnActor<AGunWeapon>(
		AGunWeapon::StaticClass(),
		GetActorLocation(),
		GetActorRotation(),
		SpawnParams);

	SecondaryWeapon = GetWorld()->SpawnActor<AMeleeWeapon>(
		AMeleeWeapon::StaticClass(),
		GetActorLocation(),
		GetActorRotation(),
		SpawnParams);

	EquipPrimaryWeapon();
}

AMyProjectPrototypeCharacter::AMyProjectPrototypeCharacter()
{
	// 모든 플레이어 직업군 및 파생 아군 봇에 공통 "Ally" 카테고리 태그 부여
	Tags.Add(FName("Ally"));

	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);

	GetCharacterMovement()->JumpZVelocity = 500.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f;
	CameraBoom->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	PrimaryActorTick.bCanEverTick = true;
}

void AMyProjectPrototypeCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {

		if (JumpAction)
		{
			EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &AMyProjectPrototypeCharacter::DoJumpStart);
			EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &AMyProjectPrototypeCharacter::DoJumpEnd);
		}

		if (MoveAction)
		{
			EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AMyProjectPrototypeCharacter::Move);
		}

		if (MouseLookAction)
		{
			EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &AMyProjectPrototypeCharacter::Look);
		}

		if (LookAction)
		{
			EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AMyProjectPrototypeCharacter::Look);
		}

		if (SprintAction)
		{
			EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Started, this, &AMyProjectPrototypeCharacter::StartSprint);
			EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Completed, this, &AMyProjectPrototypeCharacter::StopSprint);
			EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Canceled, this, &AMyProjectPrototypeCharacter::StopSprint);
		}

		if (AimAction)
		{
			EnhancedInputComponent->BindAction(AimAction, ETriggerEvent::Started, this, &AMyProjectPrototypeCharacter::StartAim);
			EnhancedInputComponent->BindAction(AimAction, ETriggerEvent::Completed, this, &AMyProjectPrototypeCharacter::StopAim);
			EnhancedInputComponent->BindAction(AimAction, ETriggerEvent::Canceled, this, &AMyProjectPrototypeCharacter::StopAim);
		}

		if (AltSkillAction)
		{
			EnhancedInputComponent->BindAction(AltSkillAction, ETriggerEvent::Started, this, &AMyProjectPrototypeCharacter::UseAltSkill);
		}

		if (FireAction)
		{
			EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Started, this, &AMyProjectPrototypeCharacter::Fire);
		}

		if (EquipPrimaryAction)
		{
			EnhancedInputComponent->BindAction(EquipPrimaryAction, ETriggerEvent::Started, this, &AMyProjectPrototypeCharacter::EquipPrimaryWeapon);
		}

		if (EquipSecondaryAction)
		{
			EnhancedInputComponent->BindAction(EquipSecondaryAction, ETriggerEvent::Started, this, &AMyProjectPrototypeCharacter::EquipSecondaryWeapon);
		}
	}
	else
	{
		UE_LOG(LogMyProjectPrototype, Error, TEXT("'%s' Failed to find an Enhanced Input component!"), *GetNameSafe(this));
	}
}

void AMyProjectPrototypeCharacter::Move(const FInputActionValue& Value)
{
	FVector2D MovementVector = Value.Get<FVector2D>();
	DoMove(MovementVector.X, MovementVector.Y);
}

void AMyProjectPrototypeCharacter::Look(const FInputActionValue& Value)
{
	FVector2D LookAxisVector = Value.Get<FVector2D>();
	DoLook(LookAxisVector.X, LookAxisVector.Y);
}

void AMyProjectPrototypeCharacter::DoMove(float Right, float Forward)
{
	if (bIsDead) return;
	if (GetController() != nullptr)
	{
		const FRotator Rotation = GetController()->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		AddMovementInput(ForwardDirection, Forward);
		AddMovementInput(RightDirection, Right);
	}
}

void AMyProjectPrototypeCharacter::DoLook(float Yaw, float Pitch)
{
	if (GetController() != nullptr)
	{
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void AMyProjectPrototypeCharacter::DoJumpStart()
{
	if (bIsDead) return;
	Jump();
}

void AMyProjectPrototypeCharacter::DoJumpEnd()
{
	StopJumping();
}

void AMyProjectPrototypeCharacter::StartSprint()
{
	if (bIsDead) return;
	bIsSprinting = true;
	UpdateMovementSpeed();
}

void AMyProjectPrototypeCharacter::StopSprint()
{
	bIsSprinting = false;
	UpdateMovementSpeed();
}

void AMyProjectPrototypeCharacter::UpdateMovementSpeed()
{
	if (bIsDead) return;
	if (bIsAiming)
	{
		GetCharacterMovement()->MaxWalkSpeed = 250.f;
	}
	else if (bIsSprinting)
	{
		// 기본 걷기 속도(500.f)의 2배
		GetCharacterMovement()->MaxWalkSpeed = 1000.f;
	}
	else
	{
		GetCharacterMovement()->MaxWalkSpeed = 500.f;
	}
}

void AMyProjectPrototypeCharacter::StartAim()
{
	if (bIsDead) return;
	bIsAiming = true;

	bUseControllerRotationYaw = true;
	GetCharacterMovement()->bOrientRotationToMovement = false;

	if (AMyProjectPrototypePlayerController* PC =
		Cast<AMyProjectPrototypePlayerController>(GetController()))
	{
		PC->SetCrosshairVisible(true);
	}

	UpdateMovementSpeed();
}

void AMyProjectPrototypeCharacter::StopAim()
{
	bIsAiming = false;

	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;

	if (AMyProjectPrototypePlayerController* PC =
		Cast<AMyProjectPrototypePlayerController>(GetController()))
	{
		PC->SetCrosshairVisible(false);
	}

	UpdateMovementSpeed();
}

void AMyProjectPrototypeCharacter::UseAltSkill()
{
	// 파생 직업 클래스(ADoctor 등)에서 override하여 사용
}

void AMyProjectPrototypeCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UpdateBarricadeRepair(DeltaTime);

	const float TargetLength = bIsAiming ? 200.f : 400.f;

	const FVector TargetOffset = bIsAiming
		? FVector(0.f, 70.f, 20.f)
		: FVector(0.f, 0.f, 60.f);

	CameraBoom->TargetArmLength = FMath::FInterpTo(
		CameraBoom->TargetArmLength,
		TargetLength,
		DeltaTime,
		10.f);

	CameraBoom->SocketOffset = FMath::VInterpTo(
		CameraBoom->SocketOffset,
		TargetOffset,
		DeltaTime,
		10.f);
}

void AMyProjectPrototypeCharacter::UpdateBarricadeRepair(float DeltaTime)
{
	const APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !PC->IsLocalController() || !IsAlive() || PC->IsMoveInputIgnored())
	{
		bRepairingBarricade = false;
		return;
	}

	const bool bRepairHeld = PC->IsInputKeyDown(EKeys::E);
	if (!bRepairHeld) bRepairingBarricade = false;
	RepairElapsed += DeltaTime;
	if (RepairElapsed < .1f) return;
	const float Elapsed = RepairElapsed;
	RepairElapsed = 0.f;

	ADefenseBarricade* Nearest = nullptr;
	double BestDistance = FMath::Square(220.0);
	const FVector Origin = GetActorLocation();
	for (TActorIterator<ADefenseBarricade> It(GetWorld()); It; ++It)
	{
		ADefenseBarricade* Section = *It;
		if (!Section->CanRepair()) continue;
		const FVector Point = Section->GetStrikePoint(Origin);
		const double Distance = FVector::DistSquared(Origin, Point);
		if (Distance >= BestDistance) continue;

		FHitResult Hit;
		FCollisionQueryParams Query(SCENE_QUERY_STAT(BarricadeRepair), false, this);
		if (GetWorld()->LineTraceSingleByChannel(Hit, Origin, Point, ECC_Visibility, Query)
			&& Hit.GetActor() != Section) continue;
		Nearest = Section;
		BestDistance = Distance;
	}
	bRepairingBarricade = Nearest && bRepairHeld;
	if (!Nearest) return;
	if (bRepairingBarricade) Nearest->Repair(15.f * Elapsed);
	if (GEngine)
	{
		const TCHAR* Action = Nearest->IsStanding() ? TEXT("REPAIR") : TEXT("REBUILD");
		GEngine->AddOnScreenDebugMessage(static_cast<uint64>(GetUniqueID()) | (1ull << 32),
			.2f, FColor::Cyan, FString::Printf(TEXT("BARRICADE %.0f%% | HOLD E TO %s"),
				Nearest->GetHealthFraction() * 100.f, Action));
	}
}

void AMyProjectPrototypeCharacter::Fire()
{
	if (bRepairingBarricade) return;
	if (bIsDead) return;
	if (IsValid(CurrentWeapon))
	{
		CurrentWeapon->Attack();
	}
}

void AMyProjectPrototypeCharacter::EquipPrimaryWeapon()
{
	if (bIsDead) return;
	if (IsValid(PrimaryWeapon))
	{
		CurrentWeapon = PrimaryWeapon;
		UE_LOG(LogTemp, Warning, TEXT("Equipped Gun"));
	}
}

void AMyProjectPrototypeCharacter::EquipSecondaryWeapon()
{
	if (bIsDead) return;
	if (IsValid(SecondaryWeapon))
	{
		CurrentWeapon = SecondaryWeapon;
		UE_LOG(LogTemp, Warning, TEXT("Equipped Melee"));
	}
}

float AMyProjectPrototypeCharacter::TakeDamage(float DamageAmount,
	const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (bIsDead || !FMath::IsFinite(DamageAmount) || DamageAmount <= 0.f) return 0.f;
	const float AppliedDamage = FMath::Min(CurrentHealth, DamageAmount);
	CurrentHealth = FMath::Max(0.f, CurrentHealth - AppliedDamage);
	UE_LOG(LogTemp, Display, TEXT("PLAYER_HEALTH HP=%.0f/%.0f Damage=%.0f"), CurrentHealth, MaxHealth, AppliedDamage);
	if (CurrentHealth <= 0.f)
	{
		bIsDead = true;
		bIsSprinting = false;
		StopAim();
		StopJumping();
		GetCharacterMovement()->StopMovementImmediately();
		GetCharacterMovement()->DisableMovement();
		if (APlayerController* PC = Cast<APlayerController>(GetController())) DisableInput(PC);
		OnDeath();
		UE_LOG(LogTemp, Display, TEXT("PLAYER_HEALTH Dead; stop and restart Play to retry"));
	}
	UpdateHealthDisplay();
	return AppliedDamage;
}

float AMyProjectPrototypeCharacter::ReceiveHeal(float HealAmount, AActor* Healer)
{
	if (bIsDead || !FMath::IsFinite(HealAmount) || HealAmount <= 0.f || CurrentHealth >= MaxHealth)
	{
		return 0.f;
	}

	const float OldHealth = CurrentHealth;
	CurrentHealth = FMath::Min(MaxHealth, CurrentHealth + HealAmount);
	const float ActualHealed = CurrentHealth - OldHealth;

	UpdateHealthDisplay();
	UE_LOG(LogTemp, Display, TEXT("CHARACTER_HEALED %s +%.0f HP (%.0f/%.0f)"),
		*GetName(), ActualHealed, CurrentHealth, MaxHealth);

	return ActualHealed;
}

void AMyProjectPrototypeCharacter::OnDeath()
{
	// Override in derived character classes (e.g., ADoctor::OnDeath)
}

void AMyProjectPrototypeCharacter::UpdateHealthDisplay()
{
	if (GEngine && IsPlayerControlled())
		GEngine->AddOnScreenDebugMessage(static_cast<uint64>(GetUniqueID()), 3600.f,
			bIsDead ? FColor::Red : FColor::White,
			bIsDead ? TEXT("HP 0 - DEAD (restart Play)") : FString::Printf(TEXT("HP %.0f / %.0f"), CurrentHealth, MaxHealth));
}

void AMyProjectPrototypeCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	UpdateHealthDisplay();
}

void AMyProjectPrototypeCharacter::EndPlay(const EEndPlayReason::Type Reason)
{
	if (GEngine) GEngine->RemoveOnScreenDebugMessage(GetUniqueID());
	if (IsValid(PrimaryWeapon)) PrimaryWeapon->Destroy();
	if (IsValid(SecondaryWeapon) && SecondaryWeapon != PrimaryWeapon) SecondaryWeapon->Destroy();
	Super::EndPlay(Reason);
}