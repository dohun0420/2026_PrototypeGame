#pragma once

#include "CoreMinimal.h"
#include "MyProjectPrototypeCharacter.h"
#include "DummyBot.generated.h"

class UWidgetComponent;

UCLASS()
class MYPROJECTPROTOTYPE_API ADummyBot : public AMyProjectPrototypeCharacter
{
	GENERATED_BODY()

public:
	ADummyBot();

	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
		AController* EventInstigator, AActor* DamageCauser) override;

	virtual float ReceiveHeal(float HealAmount, AActor* Healer) override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "UI")
	TObjectPtr<UWidgetComponent> HealthBarWidgetComp;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dummy", meta = (ClampMin = "0.1", ClampMax = "1.0"))
	float InitialHealthFraction = 0.4f;

private:
	void RefreshHealthBarUI();
};