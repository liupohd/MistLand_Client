#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MistLandHealthComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FMistLandHealthChanged, float, NewHealth, float, MaxHealth, float, Delta);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FMistLandDeath);

/**
 * Simple replicated health for MistLand actors.
 * Damage is applied only on the authoritative server.
 */
UCLASS(ClassGroup=(MistLand), meta=(BlueprintSpawnableComponent))
class MISTLAND_CLIENT_API UMistLandHealthComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UMistLandHealthComponent();

    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    /** Apply damage. Only the server should call this. Returns actual damage dealt. */
    UFUNCTION(BlueprintCallable, Category = "MistLand|Health")
    float ApplyDamage(float Amount, AActor* DamageCauser = nullptr);

    UFUNCTION(BlueprintPure, Category = "MistLand|Health")
    float GetCurrentHealth() const { return CurrentHealth; }

    UFUNCTION(BlueprintPure, Category = "MistLand|Health")
    float GetMaxHealth() const { return MaxHealth; }

    UFUNCTION(BlueprintPure, Category = "MistLand|Health")
    float GetHealthFraction() const { return MaxHealth > 0.0f ? CurrentHealth / MaxHealth : 0.0f; }

    UFUNCTION(BlueprintPure, Category = "MistLand|Health")
    bool IsAlive() const { return CurrentHealth > 0.0f; }

    UPROPERTY(BlueprintAssignable, Category = "MistLand|Health")
    FMistLandHealthChanged OnHealthChanged;

    UPROPERTY(BlueprintAssignable, Category = "MistLand|Health")
    FMistLandDeath OnDeath;

protected:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Health", meta = (ClampMin = "1"))
    float MaxHealth = 100.0f;

    UPROPERTY(ReplicatedUsing = OnRep_CurrentHealth, BlueprintReadOnly, Category = "MistLand|Health")
    float CurrentHealth = 100.0f;

    UFUNCTION()
    void OnRep_CurrentHealth(float PreviousHealth);
};
