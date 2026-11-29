#include "DummyBot.h"
#include "Blueprint/UserWidget.h"
#include "CharacterHealthBarWidget.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

ADummyBot::ADummyBot()
{
	PrimaryActorTick.bCanEverTick = false;

	AutoPossessPlayer = EAutoReceiveInput::Disabled;
	AutoPossessAI = EAutoPossessAI::Disabled;

	GetMesh()->SetSkeletalMesh(nullptr);

	// 1. 기본 실린더 도형 부착
	UStaticMeshComponent* DummyShape = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DummyShape"));
	DummyShape->SetupAttachment(RootComponent);
	DummyShape->SetRelativeScale3D(FVector(0.8f, 0.8f, 1.8f));
	DummyShape->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderAsset(
		TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderAsset.Succeeded())
	{
		DummyShape->SetStaticMesh(CylinderAsset.Object);
	}

	// 2. 머리 위 3D 체력바 위젯 컴포넌트 설정
	HealthBarWidgetComp = CreateDefaultSubobject<UWidgetComponent>(TEXT("HealthBarWidgetComp"));
	HealthBarWidgetComp->SetupAttachment(RootComponent);
	HealthBarWidgetComp->SetRelativeLocation(FVector(0.f, 0.f, 120.f));
	HealthBarWidgetComp->SetWidgetSpace(EWidgetSpace::Screen);
	HealthBarWidgetComp->SetDrawSize(FVector2D(140.f, 18.f));

	// WBP_HealthBar 위젯 블루프린트 연결 (_C 접미사 필수)
	static ConstructorHelpers::FClassFinder<UUserWidget> HealthBarClass(
		TEXT("/Game/UI/WBP_HealthBar.WBP_HealthBar_C"));
	if (HealthBarClass.Succeeded())
	{
		HealthBarWidgetComp->SetWidgetClass(HealthBarClass.Class);
	}
}

void ADummyBot::BeginPlay()
{
	Super::BeginPlay();

	// 위젯 인스턴스를 즉시 강제 생성한 뒤 초기 체력(40%)을 UI에 반영
	if (HealthBarWidgetComp)
	{
		HealthBarWidgetComp->InitWidget();
	}

	CurrentHealth = FMath::Clamp(MaxHealth * InitialHealthFraction, 1.0f, MaxHealth);
	RefreshHealthBarUI();
}

float ADummyBot::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
	AController* EventInstigator, AActor* DamageCauser)
{
	const float Applied = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	RefreshHealthBarUI();
	return Applied;
}

float ADummyBot::ReceiveHeal(float HealAmount, AActor* Healer)
{
	const float Healed = Super::ReceiveHeal(HealAmount, Healer);
	RefreshHealthBarUI();
	return Healed;
}

void ADummyBot::RefreshHealthBarUI()
{
	if (!HealthBarWidgetComp) return;

	if (UCharacterHealthBarWidget* HealthWidget = Cast<UCharacterHealthBarWidget>(HealthBarWidgetComp->GetUserWidgetObject()))
	{
		HealthWidget->UpdateHealthBar(CurrentHealth, MaxHealth);
	}
}