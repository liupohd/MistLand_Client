#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MistLandInventoryInput.generated.h"

UCLASS(ClassGroup=(MistLand), meta=(BlueprintSpawnableComponent))
class MISTLAND_CLIENT_API UMistLandInventoryInput : public UActorComponent
{
	GENERATED_BODY()

public:
	UMistLandInventoryInput();

	virtual void BeginPlay() override;

	UFUNCTION()
	void ToggleInventory();

private:
	void BindInput();
};
