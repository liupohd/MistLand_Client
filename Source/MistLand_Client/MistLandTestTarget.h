#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MistLandTestTarget.generated.h"

class UMistLandHealthComponent;

UCLASS()
class MISTLAND_CLIENT_API AMistLandTestTarget : public AActor
{
    GENERATED_BODY()

public:
    AMistLandTestTarget();

protected:
    virtual void BeginPlay() override;

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> Mesh;

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UMistLandHealthComponent> Health;
};
