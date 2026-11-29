#include "Doctor.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputAction.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "EngineUtils.h"
#include "DrawDebugHelpers.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ADoctor::ADoctor()
{
	Tags.Add(FName("Player"));

	// 메시 위치 및 회전 보정
	GetMesh()->SetRelativeLocation(FVector(0.0f, 0.0f, -90.0f));
	GetMesh()->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));

	// 1. 스켈레탈 메시 로드
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> MeshAsset(TEXT("/Game/Doctor/Asset/Character/Ch22_nonPBR.Ch22_nonPBR"));
	if (MeshAsset.Succeeded())
	{
		GetMesh()->SetSkeletalMesh(MeshAsset.Object);
	}

	// 2. 애니메이션 블루프린트(ABP_Doctor) 연결 (_C 접미사 필수)
	static ConstructorHelpers::FClassFinder<UAnimInstance> AnimBPClass(TEXT("/Game/Doctor/Asset/Animation/ABP_Doctor.ABP_Doctor_C"));
	if (AnimBPClass.Succeeded())
	{
		GetMesh()->SetAnimInstanceClass(AnimBPClass.Class);
	}

	// 3. Doctor_Montage 로드
	static ConstructorHelpers::FObjectFinder<UAnimMontage> MontageObj(TEXT("/Game/Doctor/Asset/Animation/Doctor_Montage.Doctor_Montage"));
	if (MontageObj.Succeeded())
	{
		DoctorMontage = MontageObj.Object;
	}

	// 4. 부모 클래스(AMyProjectPrototypeCharacter)의 공용 Input Action 슬롯에 Doctor 전용 IA 할당
	static ConstructorHelpers::FObjectFinder<UInputAction> JumpObj(TEXT("/Game/Doctor/Input/IA_Doctor_Jump.IA_Doctor_Jump"));
	if (JumpObj.Succeeded())
	{
		JumpAction = JumpObj.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> MoveObj(TEXT("/Game/Doctor/Input/IA_Doctor_Moving.IA_Doctor_Moving"));
	if (MoveObj.Succeeded())
	{
		MoveAction = MoveObj.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> RotateObj(TEXT("/Game/Doctor/Input/IA_Doctor_Rotate.IA_Doctor_Rotate"));
	if (RotateObj.Succeeded())
	{
		LookAction = RotateObj.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> RunObj(TEXT("/Game/Doctor/Input/IA_Doctor_Run.IA_Doctor_Run"));
	if (RunObj.Succeeded())
	{
		SprintAction = RunObj.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> AltSkillObj(TEXT("/Game/Doctor/Input/IA_Doctor_Heal.IA_Doctor_Heal"));
	if (AltSkillObj.Succeeded())
	{
		AltSkillAction = AltSkillObj.Object;
	}
}

void ADoctor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bIsDead) return;

	const bool bFalling = GetCharacterMovement()->IsFalling();

	// 1. 방향키를 떼었거나, 공중에 떴거나, 힐 이동 잠금 중이면 Run 몽타주 중지
	if (!bHasMoveInputThisFrame || bFalling || bIsHealMovementLocked)
	{
		StopRunMontage();
	}
	bHasMoveInputThisFrame = false;

	// 2. 공중 상태(IsFalling) 감지: 점프 없이 높은 곳에서 걸어 떨어졌을 때 Jump_Loop 자동 재생
	if (bFalling)
	{
		UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
		if (AnimInstance && DoctorMontage)
		{
			const bool bIsPlayingDoctorMontage = AnimInstance->Montage_IsPlaying(DoctorMontage);
			const FName CurrentSection = bIsPlayingDoctorMontage
				? AnimInstance->Montage_GetCurrentSection(DoctorMontage)
				: NAME_None;

			if (CurrentSection != FName("Jump_Start") && CurrentSection != FName("Jump_Loop"))
			{
				PlayJumpLoopMontage();
			}
		}
	}
}

void ADoctor::DoMove(float Right, float Forward)
{
	if (bIsDead || bIsHealMovementLocked) return;

	Super::DoMove(Right, Forward);

	const bool bMoving = !FMath::IsNearlyZero(Right) || !FMath::IsNearlyZero(Forward);
	if (bMoving)
	{
		bHasMoveInputThisFrame = true;

		// Shift(bIsSprinting)를 누른 상태로 지면에서 방향키 입력 시 Run 몽타주 재생
		if (bIsSprinting && !GetCharacterMovement()->IsFalling())
		{
			PlayRunMontage();
		}
	}
}

void ADoctor::StartSprint()
{
	if (bIsDead || bIsHealMovementLocked) return;
	Super::StartSprint();
}

void ADoctor::StopSprint()
{
	Super::StopSprint();
	StopRunMontage();
}

void ADoctor::DoJumpStart()
{
	if (bIsDead || bIsHealMovementLocked) return;

	const bool bCanJumpNow = CanJump();

	Super::DoJumpStart();

	if (bCanJumpNow)
	{
		PlayJumpMontage();
	}
}

void ADoctor::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);

	if (bIsDead) return;

	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (AnimInstance && DoctorMontage && AnimInstance->Montage_IsPlaying(DoctorMontage))
	{
		const FName CurrentSection = AnimInstance->Montage_GetCurrentSection(DoctorMontage);
		if (CurrentSection == FName("Jump_Start") || CurrentSection == FName("Jump_Loop"))
		{
			AnimInstance->Montage_JumpToSection(FName("Jump_Land"), DoctorMontage);
		}
	}
}

void ADoctor::OnDeath()
{
	Super::OnDeath();
	bIsHealMovementLocked = false;
	GetWorldTimerManager().ClearTimer(HealMovementLockTimer);
	PlayDieMontage();
}

void ADoctor::UseAltSkill()
{
	if (bIsDead || !GetWorld()) return;

	const double Now = GetWorld()->GetTimeSeconds();
	if (Now < NextHealTime) return;
	NextHealTime = Now + HealCooldown;

	// 0. 3.5초간 이동 및 점프 즉시 차단
	bIsHealMovementLocked = true;
	StopRunMontage();
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();

	GetWorldTimerManager().ClearTimer(HealMovementLockTimer);
	GetWorldTimerManager().SetTimer(
		HealMovementLockTimer,
		this,
		&ADoctor::UnlockHealMovement,
		HealLockDuration,
		false);

	// 1. 사거리 내에서 "Ally" 태그를 가지고 체력이 최대치 미만인 가장 가까운 아군 탐색
	AMyProjectPrototypeCharacter* BestAlly = nullptr;
	float BestDistSq = FMath::Square(HealRange);
	const FVector MyLoc = GetActorLocation();

	for (TActorIterator<AMyProjectPrototypeCharacter> It(GetWorld()); It; ++It)
	{
		AMyProjectPrototypeCharacter* Candidate = *It;
		if (!IsValid(Candidate) || Candidate == this || !Candidate->IsAlive()) continue;
		if (!Candidate->ActorHasTag(FName("Ally"))) continue;
		if (Candidate->GetHealth() >= Candidate->GetMaxHealth()) continue;

		const float DistSq = FVector::DistSquared(MyLoc, Candidate->GetActorLocation());
		if (DistSq <= BestDistSq)
		{
			BestDistSq = DistSq;
			BestAlly = Candidate;
		}
	}

	// 2. 힐 애니메이션 재생
	PlayHealMontage();

	// 3. 아군 대상이 있으면 아군 치유, 없으면 자가 치유
	if (BestAlly)
	{
		const FVector ToTarget = (BestAlly->GetActorLocation() - MyLoc).GetSafeNormal2D();
		if (!ToTarget.IsNearlyZero())
		{
			SetActorRotation(ToTarget.Rotation());
		}

		const float Healed = BestAlly->ReceiveHeal(HealAmount, this);

		DrawDebugLine(GetWorld(), MyLoc + FVector(0, 0, 50.f),
			BestAlly->GetActorLocation() + FVector(0, 0, 50.f),
			FColor::Green, false, 1.0f, 0, 4.f);

		UE_LOG(LogTemp, Display, TEXT("DOCTOR_ALT_HEAL Ally=%s Healed=%.0f"), *BestAlly->GetName(), Healed);
	}
	else
	{
		const float SelfHealed = ReceiveHeal(HealAmount, this);
		UE_LOG(LogTemp, Display, TEXT("DOCTOR_ALT_HEAL Self Healed=%.0f"), SelfHealed);
	}
}

void ADoctor::UnlockHealMovement()
{
	bIsHealMovementLocked = false;

	if (!bIsDead && GetCharacterMovement())
	{
		GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	}
}

void ADoctor::PlayRunMontage()
{
	if (bIsDead || bIsHealMovementLocked) return;

	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (AnimInstance && DoctorMontage)
	{
		if (AnimInstance->Montage_IsPlaying(DoctorMontage) &&
			AnimInstance->Montage_GetCurrentSection(DoctorMontage) == FName("Run"))
		{
			return;
		}

		AnimInstance->Montage_Play(DoctorMontage, 1.0f);
		AnimInstance->Montage_JumpToSection(FName("Run"), DoctorMontage);
		AnimInstance->Montage_SetNextSection(FName("Run"), FName("Run"), DoctorMontage);
	}
}

void ADoctor::StopRunMontage()
{
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (AnimInstance && DoctorMontage && AnimInstance->Montage_IsPlaying(DoctorMontage))
	{
		if (AnimInstance->Montage_GetCurrentSection(DoctorMontage) == FName("Run"))
		{
			AnimInstance->Montage_Stop(0.2f, DoctorMontage);
		}
	}
}

void ADoctor::PlayJumpMontage()
{
	if (bIsDead) return;

	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (AnimInstance && DoctorMontage)
	{
		AnimInstance->Montage_Play(DoctorMontage, 1.0f);
		AnimInstance->Montage_JumpToSection(FName("Jump_Start"), DoctorMontage);
		AnimInstance->Montage_SetNextSection(FName("Jump_Start"), FName("Jump_Loop"), DoctorMontage);
		AnimInstance->Montage_SetNextSection(FName("Jump_Loop"), FName("Jump_Loop"), DoctorMontage);
	}
}

void ADoctor::PlayJumpLoopMontage()
{
	if (bIsDead) return;

	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (AnimInstance && DoctorMontage)
	{
		AnimInstance->Montage_Play(DoctorMontage, 1.0f);
		AnimInstance->Montage_JumpToSection(FName("Jump_Loop"), DoctorMontage);
		AnimInstance->Montage_SetNextSection(FName("Jump_Loop"), FName("Jump_Loop"), DoctorMontage);
	}
}

void ADoctor::PlayHealMontage()
{
	if (bIsDead) return;

	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (AnimInstance && DoctorMontage)
	{
		AnimInstance->Montage_Play(DoctorMontage, 1.0f);
		AnimInstance->Montage_JumpToSection(FName("Heal"), DoctorMontage);
	}
}

void ADoctor::PlayDieMontage()
{
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (AnimInstance && DoctorMontage)
	{
		AnimInstance->Montage_Play(DoctorMontage, 1.0f);
		AnimInstance->Montage_JumpToSection(FName("Die"), DoctorMontage);
		AnimInstance->Montage_SetNextSection(FName("Die"), FName("Die_Loop"), DoctorMontage);
		AnimInstance->Montage_SetNextSection(FName("Die_Loop"), FName("Die_Loop"), DoctorMontage);
	}
}

void ADoctor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(HealMovementLockTimer);
	Super::EndPlay(EndPlayReason);
}