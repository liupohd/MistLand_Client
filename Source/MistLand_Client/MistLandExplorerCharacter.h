#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "UObject/SoftObjectPtr.h"
#include "MistLandExplorerCharacter.generated.h"

class UCameraComponent;
class USpringArmComponent;
class USkeletalMesh;
class UAnimInstance;

/**
 * Native exploration character used by the real MistLand world.
 * ACharacterMovementComponent owns standard predicted walking and jumping.
 * Special actions and stamina are validated on the authoritative world server.
 * Optional engine mannequin visuals keep gameplay independent of avatar choice.
 * A custom Blueprint or MetaHuman can replace the placeholder mesh later.
 */
UCLASS(Blueprintable)
class MISTLAND_CLIENT_API AMistLandExplorerCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AMistLandExplorerCharacter();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    /** Called by the locally controlled player. */
    void SetSprintRequested(bool bRequested);
    void RequestDodge(const FVector& DesiredWorldDirection);

    /** Toggle native CharacterMovement crouch; ready for a future slide state. */
    UFUNCTION(BlueprintCallable, Category = "MistLand|Traversal")
    void ToggleCrouch();

    /** Local-only camera zoom; does not affect gameplay or server authority. */
    void AdjustCameraZoom(float AxisValue);

    UFUNCTION(BlueprintPure, Category = "MistLand|Traversal")
    float GetStaminaFraction() const;

    UFUNCTION(BlueprintPure, Category = "MistLand|Traversal")
    float GetCurrentStamina() const { return CurrentStamina; }

    UFUNCTION(BlueprintPure, Category = "MistLand|Traversal")
    bool IsSprinting() const { return bIsSprinting; }

    /** Read native Character crouch state in ABP_Unarmed (no duplicate state). */
    UFUNCTION(BlueprintPure, Category = "MistLand|Animation")
    bool IsCrouchingForAnimation() const { return bIsCrouched; }

    /** Horizontal movement speed in cm/s for crouch idle/walk blending. */
    UFUNCTION(BlueprintPure, Category = "MistLand|Animation")
    float GetHorizontalSpeedForAnimation() const;

protected:
    /** Temporary visual defaults from the Unreal Third Person content pack.
     * If a subclass already assigns a mesh, we never replace it.
     */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Preview Character")
    TSoftObjectPtr<USkeletalMesh> PreviewCharacterMesh;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Preview Character")
    TSoftClassPtr<UAnimInstance> PreviewCharacterAnimClass;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MistLand|Camera")
    TObjectPtr<USpringArmComponent> CameraBoom;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MistLand|Camera")
    TObjectPtr<UCameraComponent> FollowCamera;

    /** Tunable movement budget; do not attach equipment power to these values. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Traversal", meta = (ClampMin = "100"))
    float JogSpeed = 500.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Traversal", meta = (ClampMin = "100"))
    float SprintSpeed = 720.0f;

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
    float DodgeImpulse = 900.0f;

    /** Native crouch tuning. Animation must come from the avatar's Anim Blueprint. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Traversal", meta = (ClampMin = "60"))
    float CrouchMoveSpeed = 240.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Traversal", meta = (ClampMin = "42"))
    float CrouchCapsuleHalfHeight = 56.0f;

protected:
    /** Camera values are local presentation settings; safe to tune per platform. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Camera", meta=(ClampMin="60", ClampMax="115"))
    float NormalCameraFov = 83.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Camera", meta=(ClampMin="60", ClampMax="115"))
    float SprintCameraFov = 92.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Camera", meta=(ClampMin="100"))
    float CameraZoomMin = 260.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Camera", meta=(ClampMin="100"))
    float CameraZoomMax = 600.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Camera")
    float CrouchCameraSocketHeight = 48.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Camera", meta=(ClampMin="1"))
    float CrouchCameraBlendSpeed = 10.0f;

private:
    /** Cosmetic anticipation only. Real sprint velocity stays server-controlled. */
    bool bLocalSprintHeld = false;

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
    void ServerRequestDodge(FVector DesiredWorldDirection);

    void PerformDodgeOnServer(const FVector& DesiredWorldDirection);
    void ApplyMovementSpeed();
};
