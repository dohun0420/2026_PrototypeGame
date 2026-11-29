#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "MonsterAnimInstance.generated.h"

UCLASS()
class MYPROJECTPROTOTYPE_API UMonsterAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

protected:
	/** ABP_Monster의 AnimGraph에서 BS_Monster_Movement에 연결할 평면 이동 속도 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
	float GroundSpeed = 0.0f;

	/** 사망 상태 여부 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Status")
	bool bIsDead = false;
};