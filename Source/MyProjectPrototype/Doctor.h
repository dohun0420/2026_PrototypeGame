#pragma once

#include "CoreMinimal.h"
#include "MyProjectPrototypeCharacter.h"
#include "Doctor.generated.h"

class UAnimMontage;

UCLASS()
class MYPROJECTPROTOTYPE_API ADoctor : public AMyProjectPrototypeCharacter
{
	GENERATED_BODY()

public:
	ADoctor();

	virtual void Tick(float DeltaTime) override;
	virtual void DoMove(float Right, float Forward) override;
	virtual void DoJumpStart() override;

	/** Doctor_Montage의 Run 섹션 재생 및 정지 */
	UFUNCTION(BlueprintCallable, Category = "Animation")
	void PlayRunMontage();

	UFUNCTION(BlueprintCallable, Category = "Animation")
	void StopRunMontage();

	/** Doctor_Montage의 JumpStart 섹션 재생 (스페이스바 점프 시) */
	UFUNCTION(BlueprintCallable, Category = "Animation")
	void PlayJumpMontage();

	/** Doctor_Montage의 JumpLoop 섹션 즉시 재생 (높은 곳에서 낙하 시) */
	UFUNCTION(BlueprintCallable, Category = "Animation")
	void PlayJumpLoopMontage();

	/** Doctor_Montage의 Heal 섹션 재생 */
	UFUNCTION(BlueprintCallable, Category = "Animation")
	void PlayHealMontage();

	/** Doctor_Montage의 Die 섹션 재생 */
	UFUNCTION(BlueprintCallable, Category = "Animation")
	void PlayDieMontage();

protected:
	virtual void StartSprint() override;
	virtual void StopSprint() override;
	virtual void Landed(const FHitResult& Hit) override;
	virtual void OnDeath() override;

private:
	/** JumpStart, JumpLoop, JumpLand, Run, Heal, Die, Die_Loop 섹션이 포함된 몽타주 에셋 */
	UPROPERTY(EditDefaultsOnly, Category = "Animation")
	UAnimMontage* DoctorMontage;

	/** 이번 프레임에 이동(방향키) 입력이 들어왔는지 체크 */
	bool bHasMoveInputThisFrame = false;
};