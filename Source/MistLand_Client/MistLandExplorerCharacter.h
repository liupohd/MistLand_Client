#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "UObject/SoftObjectPtr.h"
#include "MistLandExplorerCharacter.generated.h"

class UMistLandInventoryComponent;

class UMistLandHealthComponent;

class UCameraComponent;
class USpringArmComponent;
class USkeletalMesh;
class UAnimInstance;
class AActor;

/** Cosmetic animation signal, emitted only after server accepts the dodge.
 * Replicated together so direction and sequence cannot belong to different
 * actions when a client's animation thread observes them.
 */
USTRUCT()
struct FMistLandDodgeAnimationCue
{
    GENERATED_BODY()

    UPROPERTY()
    uint32 Sequence = 0;

    /** Server-observed launch direction in the character's local XY plane. */
    UPROPERTY()
    FVector2D LocalDirection = FVector2D(1.0f, 0.0f);

    /** Server-synchronized timestamp; negative until a dodge is accepted. */
    UPROPERTY()
    float ServerStartTimeSeconds = -1.0f;
};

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

    /** Toggle native CharacterMovement crouch; visual state is in AnimInstance. */
    UFUNCTION(BlueprintCallable, Category = "MistLand|Traversal")
    void ToggleCrouch();

    /** Local-only camera zoom; does not affect gameplay or server authority. */
    void AdjustCameraZoom(float AxisValue);

    /** Optional camera lock on an explicitly targetable world actor.
     * Cosmetic/client-only: NOT proof of hostility or combat eligibility.
     */
    UFUNCTION(BlueprintCallable, Category = "MistLand|Combat")
    void ToggleCombatTargetLock();

    UFUNCTION(BlueprintPure, Category = "MistLand|Combat")
    AActor* GetLockedCombatTarget() const;

    /** Right = +1, left = -1; only while already locked. */
    UFUNCTION(BlueprintCallable, Category = "MistLand|Combat")
    void CycleCombatTarget(int32 Direction);

    /** Animation/UMG reads replicated movement stance, not local target id. */
    UFUNCTION(BlueprintPure, Category = "MistLand|Combat")
    bool IsCombatStrafingForAnimation() const { return bCombatStrafing; }

    /** HUD targeting marker; local only, may receive null on unlock. */
    UFUNCTION(BlueprintImplementableEvent, Category = "MistLand|Combat")
    void OnLocalCombatTargetChanged(AActor* NewTarget);

    /** 0=basic attack, 1..4=class skills, 5=ultimate.
     * Slot 0 now performs a real server-authoritative basic attack.
     * Slots 1-5 remain presentation-only until skills are implemented.
     */
    UFUNCTION(BlueprintCallable, Category = "MistLand|Combat")
    void PreviewCombatSlotInput(int32 SlotIndex);

    /** Server-authoritative basic attack. Client requests, server validates and damages. */
    UFUNCTION(Server, Reliable)
    void ServerRequestBasicAttack(AActor* RequestedTarget);

    /** HUD/animation preview ONLY. Must never change HP, MP, cooldown or
     * spawn attack effects that claim to be authoritative.
     */
    UFUNCTION(BlueprintImplementableEvent, Category = "MistLand|Combat")
    void OnLocalCombatSlotPreview(int32 SlotIndex, AActor* Target);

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

    /** Server-authorized movement state, already replicated by C17. */
    UFUNCTION(BlueprintPure, Category = "MistLand|Animation")
    bool IsDodgingForAnimation() const { return bDodgeTravelActive; }

    /** Accepted dodge launch direction relative to actor at cast time:
     * X forward, Y right. Does NOT follow subsequent velocity drift.
     */
    UFUNCTION(BlueprintPure, Category = "MistLand|Animation")
    FVector2D GetDodgeDirectionForAnimation() const;

    /** Each accepted server dodge increments a sequence for AnimBP playback.
     * This is only a cosmetic cue; it does not grant abilities or damage.
     */
    UFUNCTION(BlueprintPure, Category = "MistLand|Animation")
    int32 GetDodgeSequenceForAnimation() const
    {
        return static_cast<int32>(DodgeAnimationCue.Sequence);
    }

    /** Stable direction of the latest accepted dodge even after travel ends. */
    UFUNCTION(BlueprintPure, Category = "MistLand|Animation")
    FVector2D GetDodgeCueDirectionForAnimation() const
    {
        return DodgeAnimationCue.LocalDirection;
    }

    /** Seconds since that dodge started on the synchronized server clock.
     * Returns -1 while GameState clock is not yet available.
     */
    UFUNCTION(BlueprintPure, Category = "MistLand|Animation")
    float GetDodgeCueAgeSeconds() const;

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

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MistLand|Inventory")
    TObjectPtr<UMistLandInventoryComponent> Inventory;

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
    // C18: balanced sustained dodge after PIE feedback; keep the travel window.
    // The server sets direction, speed, duration, stamina cost and cooldown.
    float DodgeImpulse = 1800.0f;

    /** Time in seconds with reduced ground braking during an authorized dodge. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Traversal", meta = (ClampMin = "0.05", ClampMax = "0.8"))
    float DodgeTravelDuration = 0.26f;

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

protected:
    /** Client-side camera/selection tuning; never use these as hit validation. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Combat", meta = (ClampMin = "100"))
    float TargetLockMaxDistance = 1800.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Combat", meta = (ClampMin = "5", ClampMax = "90"))
    float TargetLockMaxAngleDegrees = 55.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Combat", meta = (ClampMin = "1"))
    float TargetLockCameraBlendSpeed = 7.0f;

    /** Lock-on framing only: all values are presentation, not ability ranges. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Combat|Camera", meta = (ClampMin = "60", ClampMax = "115"))
    float TargetLockCameraFov = 86.0f;

    /** On approach, shorten the boom instead of adding target distance. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Combat|Camera", meta = (ClampMin = "100"))
    float TargetLockCloseReferenceDistance = 1000.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Combat|Camera", meta = (ClampMin = "0", ClampMax = "1"))
    float TargetLockProximityZoomFactor = 0.30f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Combat|Camera", meta = (ClampMin = "0"))
    float TargetLockMaximumProximityZoomIn = 210.0f;

    /** Lock-on can frame closer than the regular exploration minimum. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Combat|Camera", meta = (ClampMin = "100"))
    float TargetLockCameraMinArmLength = 185.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Combat|Camera", meta = (ClampMin = "0", ClampMax = "120"))
    float TargetLockShoulderOffset = 30.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Combat|Camera", meta = (ClampMin = "1"))
    float TargetLockCameraTransitionSpeed = 6.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Combat")
    float TargetLockAimHeight = 70.0f;

    /** A short grace period stops brief occlusion from flashing lock off. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Combat", meta = (ClampMin = "0"))
    float TargetLockOcclusionGraceSeconds = 0.65f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Combat", meta = (ClampMin = "0.02"))
    float TargetLockVisibilityInterval = 0.12f;

    /** Only tagged, line-of-sight actors are eligible for local camera lock.
     * Gameplay authority must still resolve team, identity and permissions.
     */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Combat")
    FName CombatTargetTag = FName(TEXT("MistLandCombatTarget"));

    /** Maximum distance for the basic attack (cm). */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Combat", meta = (ClampMin = "50"))
    float BasicAttackRange = 250.0f;

    /** Damage dealt by the basic attack. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Combat", meta = (ClampMin = "1"))
    float BasicAttackDamage = 15.0f;

private:
    /** Presentation-only target: never replicated or used for damage. */
    TWeakObjectPtr<AActor> LockedCombatTarget;
    bool bLocalCombatLockRequested = false;
    float TargetLockVisibilityElapsed = 0.0f;
    float TargetLockOcclusionElapsed = 0.0f;

    /** Free exploration preference is independent of combat zoom adjustment. */
    float FreeCameraArmLength = 365.0f;
    float LockedCameraZoomOffset = 0.0f;
    bool bCombatCameraFramingActive = false;

    /** Server-authoritative movement stance, NOT a combat target or attack. */
    UPROPERTY(ReplicatedUsing = OnRep_CombatStrafing)
    bool bCombatStrafing = false;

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
    float DodgeTravelEndTime = -10000.0f;

    /** Server-owned active window; replicated for consistent movement settings. */
    UPROPERTY(ReplicatedUsing = OnRep_DodgeTravel)
    bool bDodgeTravelActive = false;

    /** Sequence and launch direction are ONE replicated cosmetic payload.
     * Do not use this client-visible state to validate abilities or hits.
     */
    UPROPERTY(Replicated)
    FMistLandDodgeAnimationCue DodgeAnimationCue;

    /** Cached movement values so a future avatar/Blueprint keeps its profile. */
    bool bDodgeMovementDefaultsCaptured = false;
    float NormalGroundFriction = 7.0f;
    float NormalBrakingFriction = 7.0f;
    float NormalBrakingDecelerationWalking = 2600.0f;

    UFUNCTION()
    void OnRep_DodgeTravel();

    UFUNCTION()
    void OnRep_Sprinting();

    UFUNCTION()
    void OnRep_CombatStrafing();

    UFUNCTION(Server, Reliable)
    void ServerSetCombatStrafeRequested(bool bRequested);

    UFUNCTION(Server, Reliable)
    void ServerSetSprintRequested(bool bRequested);

    UFUNCTION(Server, Reliable)
    void ServerRequestDodge(FVector DesiredWorldDirection);

    void PerformDodgeOnServer(const FVector& DesiredWorldDirection);
    void ApplyDodgeMovementSettings();
    void ApplyMovementSpeed();
    void ApplyCombatStrafeMovement();
    void SetCombatStrafeRequested(bool bRequested);
    void SetLockedCombatTarget(AActor* NewTarget);
    bool IsSelectableCombatTarget(AActor* Candidate) const;
    bool HasCombatTargetLineOfSight(AActor* Candidate) const;
    float GetCombatCameraDesiredArmLength(const AActor* Target) const;
};
