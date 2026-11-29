#include "MonsterAnimInstance.h"
#include "MonsterCharacter.h"

void UMonsterAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	APawn* OwnerPawn = TryGetPawnOwner();
	if (!OwnerPawn) return;

	GroundSpeed = OwnerPawn->GetVelocity().Size2D();

	if (const AMonsterCharacter* Monster = Cast<AMonsterCharacter>(OwnerPawn))
	{
		bIsDead = !Monster->IsAlive();
	}
}