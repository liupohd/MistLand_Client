#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MistLandInventoryGameMode.generated.h"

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

private:
	UPROPERTY()
	class UMistLandInventoryComponent* CurrentInventory;

	UPROPERTY()
	class AMistLandInventoryHUD* InventoryHUD;
};
