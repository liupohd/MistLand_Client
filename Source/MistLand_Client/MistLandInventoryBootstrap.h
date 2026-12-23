#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MistLandInventoryBootstrap.generated.h"

UCLASS()
class MISTLAND_CLIENT_API AMistLandInventoryBootstrap : public AActor
{
	GENERATED_BODY()

public:
	AMistLandInventoryBootstrap();

	virtual void BeginPlay() override;
};
