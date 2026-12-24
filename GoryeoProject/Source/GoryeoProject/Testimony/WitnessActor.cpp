#include "Testimony/WitnessActor.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AWitnessActor::AWitnessActor()
{
	PrimaryActorTick.bCanEverTick = false;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShapeMaterial(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	// 기준점은 발밑이다. 몸통 130cm, 머리까지 약 160cm.
	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	BodyMesh->SetupAttachment(RootComponent);
	BodyMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 65.0f));
	BodyMesh->SetRelativeScale3D(FVector(0.45f, 0.45f, 1.3f));
	BodyMesh->SetCollisionProfileName(TEXT("BlockAll"));

	HeadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Head"));
	HeadMesh->SetupAttachment(RootComponent);
	HeadMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 146.0f));
	HeadMesh->SetRelativeScale3D(FVector(0.28f));
	HeadMesh->SetCollisionProfileName(TEXT("BlockAll"));

	if (CylinderMesh.Succeeded())
	{
		BodyMesh->SetStaticMesh(CylinderMesh.Object);
	}
	if (SphereMesh.Succeeded())
	{
		HeadMesh->SetStaticMesh(SphereMesh.Object);
	}
	if (ShapeMaterial.Succeeded())
	{
		BodyMesh->SetMaterial(0, ShapeMaterial.Object);
		HeadMesh->SetMaterial(0, ShapeMaterial.Object);
	}
}

void AWitnessActor::BeginPlay()
{
	Super::BeginPlay();
	ApplyPlaceholderColor();
}

void AWitnessActor::SetTestimony(const FWitnessTestimony& NewTestimony)
{
	Testimony = NewTestimony;
	ApplyPlaceholderColor();
}

FVector AWitnessActor::GetMarkLocation() const
{
	// 몸을 조금 숙이고 서 있어 머리는 발보다 앞에 있다.
	constexpr double HeadForward = 7.0;
	constexpr double GapAboveHead = 16.0;
	return GetActorLocation() + GetActorForwardVector() * HeadForward + FVector(0.0, 0.0, Testimony.StandingHeight + GapAboveHead);
}

FVector AWitnessActor::GetMouthLocation() const
{
	return GetActorLocation() + GetActorForwardVector() * 15.0 + FVector(0.0, 0.0, Testimony.StandingHeight * 0.85);
}

void AWitnessActor::SetPlaceholderVisible(bool bNewVisible)
{
	BodyMesh->SetVisibility(bNewVisible);
	HeadMesh->SetVisibility(bNewVisible);
}

void AWitnessActor::ApplyPlaceholderColor()
{
	if (UMaterialInstanceDynamic* BodyMaterial = BodyMesh->CreateDynamicMaterialInstance(0))
	{
		BodyMaterial->SetVectorParameterValue(TEXT("Color"), Testimony.PlaceholderColor);
	}
	if (UMaterialInstanceDynamic* HeadMaterial = HeadMesh->CreateDynamicMaterialInstance(0))
	{
		HeadMaterial->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.55f, 0.38f, 0.27f));
	}
}
