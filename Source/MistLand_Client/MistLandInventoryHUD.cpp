#include "MistLandInventoryHUD.h"
#include "MistLandInventorySlate.h"
#include "MistLandInventoryComponent.h"
#include "Engine/Engine.h"

void AMistLandInventoryHUD::BeginPlay()
{
	Super::BeginPlay();
}

void AMistLandInventoryHUD::SetInventory(UMistLandInventoryComponent* InInventory)
{
	Inventory = InInventory;
}

void AMistLandInventoryHUD::ToggleInventory()
{
	if (!Inventory) return;

	APlayerController* PC = GetOwningPlayerController();
	if (!PC) return;

	if (bInventoryOpen)
	{
		if (InventoryWidget.IsValid())
		{
			GEngine->GameViewport->RemoveViewportWidgetContent(InventoryWidget.ToSharedRef());
		}
		PC->SetShowMouseCursor(false);
		PC->SetInputMode(FInputModeGameOnly());
		bInventoryOpen = false;
	}
	else
	{
		if (!InventoryWidget.IsValid())
		{
			InventoryWidget = SNew(SMistLandInventory).Inventory(Inventory);
		}
		else
		{
			InventoryWidget->Refresh();
		}

		GEngine->GameViewport->AddViewportWidgetContent(InventoryWidget.ToSharedRef());
		PC->SetShowMouseCursor(true);
		PC->SetInputMode(FInputModeGameAndUI());
		bInventoryOpen = true;
	}
}
