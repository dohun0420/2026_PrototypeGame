#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "DoctorAnimInstance.generated.h"

class ACharacter;
class UCharacterMovementComponent;

UCLASS()
class MYPROJECTPROTOTYPE_API UDoctorAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

protected:
	UPROPERTY(BlueprintReadOnly, Category = "Movement")
	ACharacter* OwnerCharacter;

	UPROPERTY(BlueprintReadOnly, Category = "Movement")
	UCharacterMovementComponent* MovementComponent;

	/** BS_Doctor_Movement의 가로축(Speed)에 연결할 변수 */
	UPROPERTY(BlueprintReadOnly, Category = "Movement")
	float GroundSpeed = 0.0f;

	/** 점프/낙하 여부 */
	UPROPERTY(BlueprintReadOnly, Category = "Movement")
	bool bIsFalling = false;
};