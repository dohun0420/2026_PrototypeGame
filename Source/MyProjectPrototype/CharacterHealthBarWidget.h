#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CharacterHealthBarWidget.generated.h"

class UProgressBar;

UCLASS()
class MYPROJECTPROTOTYPE_API UCharacterHealthBarWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 체력 비율(0.0 ~ 1.0)과 색상을 갱신합니다 */
	UFUNCTION(BlueprintCallable, Category = "UI")
	void UpdateHealthBar(float CurrentHealth, float MaxHealth);

protected:
	/** 위젯 블루프린트(WBP_HealthBar) 안의 ProgressBar 이름과 반드시 일치해야 함 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> HealthProgressBar;
};