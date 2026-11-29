#include "CharacterHealthBarWidget.h"
#include "Components/ProgressBar.h"

void UCharacterHealthBarWidget::UpdateHealthBar(float CurrentHealth, float MaxHealth)
{
	if (!HealthProgressBar || MaxHealth <= 0.f) return;

	const float Percent = FMath::Clamp(CurrentHealth / MaxHealth, 0.f, 1.f);
	HealthProgressBar->SetPercent(Percent);

	// 체력 상태에 따른 색상 변화 (완치: 초록 / 치유 필요: 주황 / 위험: 빨강)
	FLinearColor BarColor = FLinearColor(0.1f, 0.85f, 0.2f, 1.0f);
	if (Percent <= 0.3f)
	{
		BarColor = FLinearColor(0.9f, 0.15f, 0.15f, 1.0f);
	}
	else if (Percent < 1.0f)
	{
		BarColor = FLinearColor(1.0f, 0.55f, 0.0f, 1.0f);
	}

	HealthProgressBar->SetFillColorAndOpacity(BarColor);
}