#include "DoctorPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "UObject/ConstructorHelpers.h"

ADoctorPlayerController::ADoctorPlayerController()
{
	// IMC 에셋 경로 (본인 프로젝트 경로에 맞게 수정 필수)
	static ConstructorHelpers::FObjectFinder<UInputMappingContext> IMCObj(TEXT("/Game/Doctor/Input/IMC_Doctor.IMC_Doctor"));
	if (IMCObj.Succeeded())
	{
		DoctorMappingContext = IMCObj.Object;
	}
}

void ADoctorPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		if (DoctorMappingContext)
		{
			Subsystem->AddMappingContext(DoctorMappingContext, 0);
		}
	}
}