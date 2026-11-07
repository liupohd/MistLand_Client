#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MistLandExplorerCharacter.generated.h"

class UCameraComponent;
class USpringArmComponent;

/**
 * Native exploration character used by the real MistLand world.
 * ACharacterMovementComponent owns standard predicted walking and jumping.
 * Special actions and stamina are validated on the authoritative world server.
 * Visual/avatar mesh will be assigned by a future character Blueprint.
 */
UCLASS(Blueprintable)
class MISTLAND_CLIENT_API AMistLandExplorerCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AMistLandExplorerCharacter();

    virtual void Tick(float DeltaSeconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    /** Called by the locally controlled player. */
    void SetSprintRequested(bool bRequested);
    void RequestDodge();

    UFUNCTION(BlueprintPure, Category = "MistLand|Traversal")
    float GetStaminaFraction() const;

    UFUNCTION(BlueprintPure, Category = "MistLand|Traversal")
    float GetCurrentStamina() const { return CurrentStamina; }

    UFUNCTION(BlueprintPure, Category = "MistLand|Traversal")
    bool IsSprinting() const { return bIsSprinting; }

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MistLand|Camera")
    TObjectPtr<USpringArmComponent> CameraBoom;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MistLand|Camera")
    TObjectPtr<UCameraComponent> FollowCamera;

    /** Tunable movement budget; do not attach equipment power to these values. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Traversal", meta = (ClampMin = "100"))
    float JogSpeed = 440.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Traversal", meta = (ClampMin = "100"))
    float SprintSpeed = 650.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Traversal", meta = (ClampMin = "1"))
    float MaxStamina = 100.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Traversal", meta = (ClampMin = "0"))
    float SprintCostPerSecond = 15.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Traversal", meta = (ClampMin = "0"))
    float StaminaRegenPerSecond = 18.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Traversal", meta = (ClampMin = "0"))
    float StaminaRegenDelay = 1.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Traversal", meta = (ClampMin = "0"))
    float DodgeStaminaCost = 25.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Traversal", meta = (ClampMin = "0.1"))
    float DodgeCooldown = 0.85f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Traversal", meta = (ClampMin = "0"))
    float DodgeImpulse = 850.0f;

private:
    /** Only the owner needs precise stamina data. */
    UPROPERTY(Replicated)
    float CurrentStamina = 100.0f;

    /** All peers need this for animation state and speed. */
    UPROPERTY(ReplicatedUsing = OnRep_Sprinting)
    bool bIsSprinting = false;

    /** Server-only intention; cleared on depletion and dodge. */
    bool bSprintRequested = false;
    float LastStaminaSpendTime = -10000.0f;
    float LastDodgeTime = -10000.0f;

    UFUNCTION()
    void OnRep_Sprinting();

    UFUNCTION(Server, Reliable)
    void ServerSetSprintRequested(bool bRequested);

    UFUNCTION(Server, Reliable)
    void ServerRequestDodge();

    void PerformDodgeOnServer();
    void ApplyMovementSpeed();
};
