#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "MistLandInventoryHUD.generated.h"

class SMistLandInventory;
class UMistLandInventoryComponent;

UCLASS()
class MISTLAND_CLIENT_API AMistLandInventoryHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category="Inventory")
	void ToggleInventory();

	UFUNCTION(BlueprintCallable, Category="Inventory")
	void SetInventory(UMistLandInventoryComponent* InInventory);

private:
	TSharedPtr<SMistLandInventory> InventoryWidget;
	bool bInventoryOpen = false;

	UPROPERTY()
	UMistLandInventoryComponent* Inventory;
};
