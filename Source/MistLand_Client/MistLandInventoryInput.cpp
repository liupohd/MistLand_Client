#include "MistLandInventoryInput.h"
#include "MistLandInventoryGameMode.h"
#include "GameFramework/PlayerController.h"
#include "Components/InputComponent.h"

UMistLandInventoryInput::UMistLandInventoryInput()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UMistLandInventoryInput::BeginPlay()
{
	Super::BeginPlay();
	BindInput();
}

void UMistLandInventoryInput::BindInput()
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn) return;

	APlayerController* PC = Cast<APlayerController>(Pawn->GetController());
	if (!PC || !PC->InputComponent) return;

	PC->InputComponent->BindKey(EKeys::I, IE_Pressed, this, &UMistLandInventoryInput::ToggleInventory);
	UE_LOG(LogTemp, Log, TEXT("Inventory input bound to I"));
}

void UMistLandInventoryInput::ToggleInventory()
{
	if (AMistLandInventoryGameMode* GM = Cast<AMistLandInventoryGameMode>(GetWorld()->GetAuthGameMode()))
	{
		GM->ToggleInventory();
	}
}
