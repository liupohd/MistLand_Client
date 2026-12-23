#include "MistLandInventoryGameMode.h"
#include "MistLandInventoryComponent.h"
#include "MistLandInventoryUI.h"
#include "GameFramework/Pawn.h"
#include "Blueprint/UserWidget.h"

AMistLandInventoryGameMode::AMistLandInventoryGameMode()
{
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

	UE_LOG(LogTemp, Log, TEXT("Inventory ready for %s"), *Pawn->GetName());
}

void AMistLandInventoryGameMode::ToggleInventory()
{
	if (!CurrentInventory) return;

	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC) return;

	if (InventoryUI && InventoryUI->IsInViewport())
	{
		InventoryUI->RemoveFromParent();
		PC->SetShowMouseCursor(false);
		PC->SetInputMode(FInputModeGameOnly());
	}
	else
	{
		if (!InventoryUI && InventoryUIClass)
		{
			InventoryUI = CreateWidget<UMistLandInventoryUI>(PC, InventoryUIClass);
		}
		if (InventoryUI)
		{
			InventoryUI->SetInventory(CurrentInventory);
			InventoryUI->AddToViewport();
			PC->SetShowMouseCursor(true);
			PC->SetInputMode(FInputModeGameAndUI());
		}
	}
}
