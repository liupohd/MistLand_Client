#include "MistLandInventoryGameMode.h"
#include "MistLandInventoryComponent.h"
#include "MistLandInventoryHUD.h"
#include "GameFramework/Pawn.h"

AMistLandInventoryGameMode::AMistLandInventoryGameMode()
{
	HUDClass = AMistLandInventoryHUD::StaticClass();
}

void AMistLandInventoryGameMode::BeginPlay()
{
	Super::BeginPlay();

	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		if (APlayerController* PC = It->Get())
		{
			if (APawn* Pawn = PC->GetPawn())
			{
				SetupInventoryForPawn(Pawn);
			}
			InventoryHUD = Cast<AMistLandInventoryHUD>(PC->GetHUD());
		}
	}
}

void AMistLandInventoryGameMode::SetupInventoryForPawn(APawn* Pawn)
{
	if (!Pawn) return;

	CurrentInventory = Pawn->FindComponentByClass<UMistLandInventoryComponent>();
	if (!CurrentInventory)
	{
		CurrentInventory = NewObject<UMistLandInventoryComponent>(Pawn, TEXT("InventoryComponent"));
		CurrentInventory->RegisterComponent();
		Pawn->AddInstanceComponent(CurrentInventory);
	}

	CurrentInventory->AddToBag(1001, 10);
	CurrentInventory->AddToBag(1002, 5, true);
	CurrentInventory->AddToBag(2001, 1);
	CurrentInventory->Gold = 1000;
	CurrentInventory->Coin = 500;

	if (InventoryHUD)
	{
		InventoryHUD->SetInventory(CurrentInventory);
	}

	UE_LOG(LogTemp, Log, TEXT("Inventory ready for %s"), *Pawn->GetName());
}

void AMistLandInventoryGameMode::ToggleInventory()
{
	if (InventoryHUD)
	{
		InventoryHUD->ToggleInventory();
	}
}
