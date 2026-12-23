#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CheatManager.h"
#include "MistLandInventoryCheat.generated.h"

UCLASS()
class MISTLAND_CLIENT_API UMistLandInventoryCheat : public UCheatManager
{
	GENERATED_BODY()

public:
	UFUNCTION(Exec)
	void OpenInventory();

	UFUNCTION(Exec)
	void CloseInventory();
};
