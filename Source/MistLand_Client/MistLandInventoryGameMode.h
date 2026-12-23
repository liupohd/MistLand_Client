#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MistLandInventoryGameMode.generated.h"

class UMistLandInventoryUI;

UCLASS()
class MISTLAND_CLIENT_API AMistLandInventoryGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AMistLandInventoryGameMode();

	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category="Inventory")
	void SetupInventoryForPawn(APawn* Pawn);

	UFUNCTION(BlueprintCallable, Category="Inventory")
	void ToggleInventory();

	UPROPERTY(EditDefaultsOnly, Category="UI")
	TSubclassOf<UMistLandInventoryUI> InventoryUIClass;

private:
	UPROPERTY()
	UMistLandInventoryUI* InventoryUI;

	UPROPERTY()
	class UMistLandInventoryComponent* CurrentInventory;
};
