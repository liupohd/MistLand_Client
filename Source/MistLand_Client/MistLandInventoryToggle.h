#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MistLandInventoryToggle.generated.h"

class SMistLandInventory;

UCLASS(ClassGroup=(MistLand), meta=(BlueprintSpawnableComponent))
class MISTLAND_CLIENT_API UMistLandInventoryToggle : public UActorComponent
{
	GENERATED_BODY()

public:
	UMistLandInventoryToggle();

	virtual void BeginPlay() override;

	UFUNCTION()
	void Toggle();

private:
	void BindKey();
	void ShowInventory();
	void HideInventory();

	TSharedPtr<SMistLandInventory> Widget;
	bool bOpen = false;
};
