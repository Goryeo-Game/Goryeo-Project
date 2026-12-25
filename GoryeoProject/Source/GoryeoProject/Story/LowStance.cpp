#include "Story/LowStance.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GoryeoProjectCharacter.h"
#include "InputCoreTypes.h"

namespace LowStanceSettings
{
	constexpr double HeightDrop = 72.0;
	constexpr float SpeedScale = 0.55f;
}

void FLowStance::Begin(AGoryeoProjectCharacter* NewCharacter)
{
	Character = NewCharacter;
	Amount = 0.0f;
	if (NewCharacter)
	{
		StandingMeshHeight = NewCharacter->GetFirstPersonMesh()->GetRelativeLocation().Z;
		StandingSpeed = NewCharacter->GetCharacterMovement()->MaxWalkSpeed;
	}
}

void FLowStance::Update(float DeltaTime, bool bHoldLow)
{
	AGoryeoProjectCharacter* Owner = Character.Get();
	const APlayerController* Controller = Owner ? Cast<APlayerController>(Owner->GetController()) : nullptr;
	if (!Controller)
	{
		return;
	}

	const bool bWantsLow = bHoldLow || Controller->IsInputKeyDown(EKeys::C) || Controller->IsInputKeyDown(EKeys::Gamepad_RightThumbstick);
	Amount = FMath::FInterpConstantTo(Amount, bWantsLow ? 1.0f : 0.0f, DeltaTime, 4.0f);

	// 카메라가 이 메시에 붙어 있다. 메시는 보이지 않으므로 통째로 내린다.
	USkeletalMeshComponent* Mesh = Owner->GetFirstPersonMesh();
	FVector MeshLocation = Mesh->GetRelativeLocation();
	MeshLocation.Z = StandingMeshHeight - LowStanceSettings::HeightDrop * FMath::SmoothStep(0.0f, 1.0f, Amount);
	Mesh->SetRelativeLocation(MeshLocation);
	Owner->GetCharacterMovement()->MaxWalkSpeed = StandingSpeed * FMath::Lerp(1.0f, LowStanceSettings::SpeedScale, Amount);
}

void FLowStance::End()
{
	if (AGoryeoProjectCharacter* Owner = Character.Get())
	{
		FVector MeshLocation = Owner->GetFirstPersonMesh()->GetRelativeLocation();
		MeshLocation.Z = StandingMeshHeight;
		Owner->GetFirstPersonMesh()->SetRelativeLocation(MeshLocation);
		Owner->GetCharacterMovement()->MaxWalkSpeed = StandingSpeed;
	}
	Character.Reset();
	Amount = 0.0f;
}
