#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MistLandTestTarget.generated.h"

class UMistLandHealthComponent;
class UMaterialInstanceDynamic;

UCLASS()
class MISTLAND_CLIENT_API AMistLandTestTarget : public AActor
{
    GENERATED_BODY()

public:
    AMistLandTestTarget();

protected:
    virtual void BeginPlay() override;

    UFUNCTION()
    void OnDamaged(float NewHealth, float MaxHealth, float Delta);

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> Mesh;

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UMistLandHealthComponent> Health;

    UPROPERTY()
    TObjectPtr<UMaterialInstanceDynamic> DynMaterial;

    FTimerHandle FlashTimer;
    void ResetColor();
};
