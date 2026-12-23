#include "MistLandInventoryInput.h"
#include "MistLandInventoryGameMode.h"
#include "GameFramework/PlayerController.h"
#include "Components/InputComponent.h"

UMistLandInventoryInput::UMistLandInventoryInput()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UMistLandInventoryInput::BeginPlay()
{
	Super::BeginPlay();
	GetWorld()->GetTimerManager().SetTimerForNextTick(this, &UMistLandInventoryInput::BindInput);
}

void UMistLandInventoryInput::BindInput()
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn)
	{
		UE_LOG(LogTemp, Warning, TEXT("InventoryInput: No pawn"));
		return;
	}

	APlayerController* PC = Cast<APlayerController>(Pawn->GetController());
	if (!PC)
	{
		UE_LOG(LogTemp, Warning, TEXT("InventoryInput: No controller, retrying..."));
		GetWorld()->GetTimerManager().SetTimerForNextTick(this, &UMistLandInventoryInput::BindInput);
		return;
	}

	if (!PC->InputComponent)
	{
		UE_LOG(LogTemp, Warning, TEXT("InventoryInput: No InputComponent, retrying..."));
		GetWorld()->GetTimerManager().SetTimerForNextTick(this, &UMistLandInventoryInput::BindInput);
		return;
	}

	PC->InputComponent->BindKey(EKeys::I, IE_Pressed, this, &UMistLandInventoryInput::ToggleInventory);
	UE_LOG(LogTemp, Log, TEXT("Inventory input bound to I"));
	PrimaryComponentTick.bCanEverTick = false;
}

void UMistLandInventoryInput::ToggleInventory()
{
	UE_LOG(LogTemp, Log, TEXT("I pressed!"));
	if (AMistLandInventoryGameMode* GM = Cast<AMistLandInventoryGameMode>(GetWorld()->GetAuthGameMode()))
	{
		GM->ToggleInventory();
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("InventoryInput: GameMode is not MistLandInventoryGameMode"));
	}
}
