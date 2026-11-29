#include "DoctorGameMode.h"
#include "Doctor.h"
#include "DoctorPlayerController.h"

ADoctorGameMode::ADoctorGameMode()
{
	DefaultPawnClass = ADoctor::StaticClass();
	PlayerControllerClass = ADoctorPlayerController::StaticClass();
}