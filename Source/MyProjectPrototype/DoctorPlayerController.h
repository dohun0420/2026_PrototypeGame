#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "DoctorPlayerController.generated.h"

class UInputMappingContext;

UCLASS()
class MYPROJECTPROTOTYPE_API ADoctorPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ADoctorPlayerController();

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	UInputMappingContext* DoctorMappingContext;
};