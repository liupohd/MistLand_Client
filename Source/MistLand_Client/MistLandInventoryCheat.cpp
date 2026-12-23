#include "MistLandInventoryCheat.h"
#include "MistLandInventoryComponent.h"
#include "MistLandInventoryHUD.h"
#include "GameFramework/PlayerController.h"

void UMistLandInventoryCheat::OpenInventory()
{
	APlayerController* PC = GetOuterAPlayerController();
	if (!PC) return;

	APawn* Pawn = PC->GetPawn();
	if (!Pawn) return;

	UMistLandInventoryComponent* Inv = Pawn->FindComponentByClass<UMistLandInventoryComponent>();
	if (!Inv)
	{
		UE_LOG(LogTemp, Warning, TEXT("No inventory component"));
		return;
	}

	bool bHasItems = false;
	for (const auto& Item : Inv->BagSlots)
	{
		if (Item.IsValid()) { bHasItems = true; break; }
	}
	if (!bHasItems)
	{
		Inv->AddToBag(1001, 10);
		Inv->AddToBag(1002, 5, true);
		Inv->Gold = 1000;
	}

	if (AMistLandInventoryHUD* HUD = Cast<AMistLandInventoryHUD>(PC->GetHUD()))
	{
		HUD->SetInventory(Inv);
		HUD->ToggleInventory();
		UE_LOG(LogTemp, Log, TEXT("Inventory opened"));
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("HUD is not MistLandInventoryHUD. Set GameMode to MistLandInventoryGameMode."));
	}
}

void UMistLandInventoryCheat::CloseInventory()
{
	APlayerController* PC = GetOuterAPlayerController();
	if (!PC) return;

	if (AMistLandInventoryHUD* HUD = Cast<AMistLandInventoryHUD>(PC->GetHUD()))
	{
		HUD->ToggleInventory();
	}
}
