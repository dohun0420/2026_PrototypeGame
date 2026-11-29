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

	/** Alt 키(또는 매핑된 스킬 키) 입력 시 실행: 3.5초 이동 고정 후 주변 "Ally" 아군 치유 */
	virtual void UseAltSkill() override;

	/** Doctor_Montage의 Run 섹션 재생 및 정지 */
	UFUNCTION(BlueprintCallable, Category = "Animation")
	void PlayRunMontage();

	UFUNCTION(BlueprintCallable, Category = "Animation")
	void StopRunMontage();

	/** Doctor_Montage의 Jump_Start 섹션 재생 (스페이스바 점프 시) */
	UFUNCTION(BlueprintCallable, Category = "Animation")
	void PlayJumpMontage();

	/** Doctor_Montage의 Jump_Loop 섹션 즉시 재생 (높은 곳에서 낙하 시) */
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
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Skill|Heal")
	float HealAmount = 30.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Skill|Heal")
	float HealRange = 350.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Skill|Heal")
	float HealCooldown = 1.5f;

	/** 힐 시전 시 이동이 제한되는 시간(초) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Skill|Heal")
	float HealLockDuration = 3.5f;

private:
	/** 3.5초 후 이동 제한을 해제하는 타이머 콜백 */
	void UnlockHealMovement();

	/** Jump_Start, Jump_Loop, Jump_Land, Run, Heal, Die, Die_Loop 섹션이 포함된 몽타주 에셋 */
	UPROPERTY(EditDefaultsOnly, Category = "Animation")
	UAnimMontage* DoctorMontage;

	/** 이번 프레임에 이동(방향키) 입력이 들어왔는지 체크 */
	bool bHasMoveInputThisFrame = false;

	/** 힐 시전으로 인한 이동 잠금 여부 */
	bool bIsHealMovementLocked = false;

	/** 다음 힐 시전 가능 시간 */
	double NextHealTime = 0.0;

	/** 이동 잠금 해제용 타이머 핸들 */
	FTimerHandle HealMovementLockTimer;
};