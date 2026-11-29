#include "MonsterCharacter.h"
#include "MonsterAIController.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "AIController.h"
#include "BrainComponent.h"
#include "ColonyCore.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "MyProjectPrototypeCharacter.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "DefenseBarricade.h"

AMonsterCharacter::AMonsterCharacter()
{
	PrimaryActorTick.bCanEverTick = false;
	AIControllerClass = AMonsterAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	// 1. 외형: Mutant 스켈레탈 메시
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> MutantMesh(
		TEXT("/Game/Monster_Asset_Proto/Mutant.Mutant"));
	if (MutantMesh.Succeeded())
	{
		GetMesh()->SetSkeletalMesh(MutantMesh.Object);
	}
	GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -96.f));
	GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// 2. AnimBP 연결 (_C 접미사 필수)
	GetMesh()->SetAnimationMode(EAnimationMode::AnimationBlueprint);
	static ConstructorHelpers::FClassFinder<UAnimInstance> AnimBPClass(
		TEXT("/Game/Monster_Asset_Proto/Animation/ABP_Monster.ABP_Monster_C"));
	if (AnimBPClass.Succeeded())
	{
		GetMesh()->SetAnimInstanceClass(AnimBPClass.Class);
	}

	// 3. 몬스터 몽타주 로드 (Attack, Die 섹션 포함)
	static ConstructorHelpers::FObjectFinder<UAnimMontage> MontageAsset(
		TEXT("/Game/Monster_Asset_Proto/Animation/Monster_Montage.Monster_Montage"));
	if (MontageAsset.Succeeded())
	{
		MonsterMontage = MontageAsset.Object;
	}

	GetCharacterMovement()->MaxWalkSpeed = 350.f;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	bUseControllerRotationYaw = false;
}

void AMonsterCharacter::BeginPlay()
{
	Super::BeginPlay();
	CurrentHealth = MaxHealth;
}

void AMonsterCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
}

void AMonsterCharacter::PlayMontageSection(FName SectionName, float PlayRate)
{
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (AnimInstance && MonsterMontage)
	{
		AnimInstance->Montage_Play(MonsterMontage, PlayRate);
		AnimInstance->Montage_JumpToSection(SectionName, MonsterMontage);
	}
}

float AMonsterCharacter::TakeDamage(
	float DamageAmount,
	const FDamageEvent& DamageEvent,
	AController* EventInstigator,
	AActor* DamageCauser)
{
	if (bIsDead || CurrentHealth <= 0.f || !FMath::IsFinite(DamageAmount) || DamageAmount <= 0.f)
	{
		return 0.f;
	}

	const float AppliedDamage = FMath::Min(DamageAmount, CurrentHealth);
	CurrentHealth -= AppliedDamage;

	UE_LOG(LogTemp, Warning, TEXT("%s Health: %.0f / %.0f"), *GetName(), CurrentHealth, MaxHealth);

	if (CurrentHealth <= 0.f)
	{
		bIsDead = true;
		CancelMeleeAttack();
		GetCharacterMovement()->StopMovementImmediately();
		GetCharacterMovement()->DisableMovement();
		if (AMonsterAIController* AI = Cast<AMonsterAIController>(GetController()))
		{
			AI->StopMovement();
			if (AI->GetBrainComponent()) AI->GetBrainComponent()->StopLogic(TEXT("Monster dead"));
		}
		SetActorEnableCollision(false);

		// 몽타주의 Die 섹션 재생 후 5초 뒤 소멸
		PlayMontageSection(FName("Die"), 1.0f);
		SetLifeSpan(4.0f);
	}

	return AppliedDamage;
}

bool AMonsterCharacter::CanReachMeleeTarget(const AActor* Target) const
{
	return IsValidAttackTarget(const_cast<AActor*>(Target), false);
}

bool AMonsterCharacter::IsValidAttackTarget(AActor* Target, bool bCheckDirection) const
{
	if (const ADefenseBarricade* Barricade = Cast<ADefenseBarricade>(Target))
	{
		if (!Barricade->IsStanding()) return false;

		FVector MC, ME, BC, BE;
		GetActorBounds(true, MC, ME);
		Target->GetActorBounds(true, BC, BE);
		const float Dx = FMath::Max(0.f, FMath::Abs(MC.X - BC.X) - (ME.X + BE.X));
		const float Dy = FMath::Max(0.f, FMath::Abs(MC.Y - BC.Y) - (ME.Y + BE.Y));
		const float Dz = FMath::Max(0.f, FMath::Abs(MC.Z - BC.Z) - (ME.Z + BE.Z));
		return FMath::Sqrt(Dx * Dx + Dy * Dy) <= AttackReach && Dz <= 80.f;
	}

	if (!IsAlive() || !IsValid(Target)) return false;
	const AMyProjectPrototypeCharacter* Player = Cast<AMyProjectPrototypeCharacter>(Target);
	const AColonyCore* Core = Cast<AColonyCore>(Target);
	if ((!Player || !Player->IsAlive()) && (!Core || !Core->IsAlive())) return false;
	const float TargetRadius = Player ? Player->GetCapsuleComponent()->GetScaledCapsuleRadius() : Core->GetTargetRadius();
	const FVector Delta = Target->GetActorLocation() - GetActorLocation();
	const float Gap = FMath::Max(0.f, Delta.Size2D()
		- GetCapsuleComponent()->GetScaledCapsuleRadius()
		- TargetRadius);
	if (Gap > AttackReach || FMath::Abs(Delta.Z) > 300.f) return false;
	if (bCheckDirection && FVector::DotProduct(Delta.GetSafeNormal2D(), AttackForward) < .573576f) return false;
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(MonsterAttackVisibility), false, this);
	const bool bBlocked = GetWorld()->LineTraceSingleByChannel(Hit, GetActorLocation(), Target->GetActorLocation(), ECC_Visibility, Params);
	return !bBlocked || Hit.GetActor() == Target;
}

bool AMonsterCharacter::TryStartMeleeAttack(AActor* Target)
{
	if (bIsDead || bAttackInProgress || GetWorld()->GetTimeSeconds() < NextAttackTime || !IsValidAttackTarget(Target, false)) return false;
	AttackTarget = Target;
	AttackForward = (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
	if (AttackForward.IsNearlyZero()) AttackForward = GetActorForwardVector();
	bAttackInProgress = true;
	bDamageApplied = false;
	AttackPhase = TEXT("Windup");
	NextAttackTime = GetWorld()->GetTimeSeconds() + FMath::Max(.01f, AttackCooldown);
	GetCharacterMovement()->StopMovementImmediately();
	if (AAIController* AI = Cast<AAIController>(GetController())) AI->StopMovement();
	GetCharacterMovement()->bOrientRotationToMovement = false;
	SetActorRotation(AttackForward.Rotation());

	// 몽타주의 Attack 섹션 재생
	PlayMontageSection(FName("Attack"), 1.0f);

	if (bShowAttackDebug)
	{
		const FVector Origin = GetActorLocation() + FVector(0, 0, 110);
		DrawDebugDirectionalArrow(GetWorld(), Origin, Origin + AttackForward * 220.f, 30.f, FColor::Yellow, false, WindupSeconds, 0, 5.f);
		DrawDebugString(GetWorld(), Origin + FVector(0, 0, 25), TEXT("ATTACK!"), nullptr, FColor::Yellow, WindupSeconds, true);
	}
	UE_LOG(LogTemp, Display, TEXT("MONSTER_ATTACK %s Windup"), *GetName());
	GetWorldTimerManager().SetTimer(PhaseTimer, this, &ThisClass::BeginHitWindow, FMath::Max(.01f, WindupSeconds), false);
	return true;
}

void AMonsterCharacter::BeginHitWindow()
{
	if (!IsAlive() || !bAttackInProgress) return;
	AttackPhase = TEXT("Strike");
	CheckMeleeHit();
	GetWorldTimerManager().SetTimer(HitTimer, this, &ThisClass::CheckMeleeHit, .03f, true);
	GetWorldTimerManager().SetTimer(PhaseTimer, this, &ThisClass::BeginRecovery, FMath::Max(.01f, HitWindowSeconds), false);
}

void AMonsterCharacter::CheckMeleeHit()
{
	if (!IsAlive() || !bAttackInProgress || AttackPhase != TEXT("Strike") || bDamageApplied) return;
	AActor* Target = AttackTarget.Get();
	if (!IsValidAttackTarget(Target, true)) return;

	if (Cast<ADefenseBarricade>(Target))
	{
		bDamageApplied = true;
		const float Applied = UGameplayStatics::ApplyDamage(Target, AttackDamage, GetController(), this, UDamageType::StaticClass());
		UE_LOG(LogTemp, Display, TEXT("MONSTER_ATTACK %s Hit Barricade Damage=%.0f"), *GetName(), Applied);
		return;
	}

	const float Radius = GetCapsuleComponent()->GetScaledCapsuleRadius();
	const FVector Start = GetActorLocation() + AttackForward * (Radius + 5.f);
	const FVector End = GetActorLocation() + AttackForward * (Radius + AttackReach);
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(MonsterMeleeSweep), false, this);
	const bool bHit = GetWorld()->SweepSingleByChannel(Hit, Start, End, FQuat::Identity,
		ECC_Pawn, FCollisionShape::MakeSphere(35.f), Params);
	if (bShowAttackDebug) DrawDebugLine(GetWorld(), Start, End, FColor::Red, false, .2f, 0, 5.f);
	if (bHit && Hit.GetActor() == Target)
	{
		bDamageApplied = true;
		const float Applied = UGameplayStatics::ApplyDamage(Target, AttackDamage, GetController(), this, UDamageType::StaticClass());
		UE_LOG(LogTemp, Display, TEXT("MONSTER_ATTACK %s Hit Damage=%.0f"), *GetName(), Applied);
	}
}

void AMonsterCharacter::BeginRecovery()
{
	GetWorldTimerManager().ClearTimer(HitTimer);
	if (!IsAlive() || !bAttackInProgress) return;
	AttackPhase = TEXT("Recovery");
	UE_LOG(LogTemp, Display, TEXT("MONSTER_ATTACK %s Recovery"), *GetName());
	GetWorldTimerManager().SetTimer(PhaseTimer, this, &ThisClass::FinishMeleeAttack, FMath::Max(.01f, RecoverySeconds), false);
}

void AMonsterCharacter::FinishMeleeAttack()
{
	bAttackInProgress = false;
	AttackPhase = TEXT("Idle");
	AttackTarget.Reset();
	GetCharacterMovement()->bOrientRotationToMovement = true;
}

void AMonsterCharacter::CancelMeleeAttack()
{
	GetWorldTimerManager().ClearTimer(PhaseTimer);
	GetWorldTimerManager().ClearTimer(HitTimer);
	FinishMeleeAttack();
}

void AMonsterCharacter::EndPlay(const EEndPlayReason::Type Reason)
{
	CancelMeleeAttack();
	Super::EndPlay(Reason);
}