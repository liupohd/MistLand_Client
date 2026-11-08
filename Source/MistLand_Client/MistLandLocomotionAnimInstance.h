#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "MistLandLocomotionAnimInstance.generated.h"

class UAnimMontage;
class UAnimSequenceBase;

/**
 * Animation-only bridge for the existing explorer character.
 * No second pawn, movement component, stamina logic or combat authority.
 * Duplicate ABP_Unarmed locally and reparent its COPY to this class.
 */
UCLASS(Blueprintable)
class MISTLAND_CLIENT_API UMistLandLocomotionAnimInstance : public UAnimInstance
{
    GENERATED_BODY()

public:
    virtual void NativeInitializeAnimation() override;
    virtual void NativeUpdateAnimation(float DeltaSeconds) override;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "MistLand|Animation|Locomotion")
    float MistLandSpeed = 0.0f;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "MistLand|Animation|Locomotion")
    float MistLandForwardSpeed = 0.0f;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "MistLand|Animation|Locomotion")
    float MistLandRightSpeed = 0.0f;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "MistLand|Animation|Locomotion")
    float MistLandMoveDirectionDegrees = 0.0f;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "MistLand|Animation|Locomotion")
    bool bMistLandIsMoving = false;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "MistLand|Animation|Locomotion")
    bool bMistLandIsFalling = false;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "MistLand|Animation|Locomotion")
    bool bMistLandIsSprinting = false;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "MistLand|Animation|Combat")
    bool bMistLandIsCombatStrafing = false;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "MistLand|Animation|Dodge")
    bool bMistLandIsDodging = false;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "MistLand|Animation|Dodge")
    FVector2D MistLandDodgeDirection = FVector2D::ZeroVector;

    /** Native, replicated ACharacter crouch state. Never infer from camera Z. */
    UPROPERTY(Transient, BlueprintReadOnly, Category = "MistLand|Animation|Crouch")
    bool bMistLandIsCrouching = false;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "MistLand|Animation|Crouch")
    bool bMistLandCrouchMoving = false;

    /** Speed parameter for future proper crouch Blend Space. */
    UPROPERTY(Transient, BlueprintReadOnly, Category = "MistLand|Animation|Crouch")
    float MistLandCrouchSpeed = 0.0f;

    /** Smooth stance factor for a future layered crouch state. */
    UPROPERTY(Transient, BlueprintReadOnly, Category = "MistLand|Animation|Crouch")
    float MistLandCrouchBlendAlpha = 0.0f;

protected:
    /** Optional in-place montage assets: they require a matching ABP Slot. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Animation|Dodge")
    TObjectPtr<UAnimMontage> DodgeForwardMontage;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Animation|Dodge")
    TObjectPtr<UAnimMontage> DodgeBackwardMontage;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Animation|Dodge")
    TObjectPtr<UAnimMontage> DodgeLeftMontage;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Animation|Dodge")
    TObjectPtr<UAnimMontage> DodgeRightMontage;

    /** Optional raw sequences; dynamically played in DefaultSlot when no
     * dedicated Montage is assigned. Slots must exist in the AnimGraph.
     */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Animation|Dodge")
    TObjectPtr<UAnimSequenceBase> DodgeForwardSequence;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Animation|Dodge")
    TObjectPtr<UAnimSequenceBase> DodgeBackwardSequence;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Animation|Dodge")
    TObjectPtr<UAnimSequenceBase> DodgeLeftSequence;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Animation|Dodge")
    TObjectPtr<UAnimSequenceBase> DodgeRightSequence;

    /** Set a real idle + walk sequence in Class Defaults. If installed, the
     * AnimInstance blends between them with dynamic Montages in DefaultSlot.
     * For polished movement, a 1D/2D crouch Blend Space is preferred later.
     */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Animation|Crouch")
    TObjectPtr<UAnimSequenceBase> CrouchIdleSequence;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Animation|Crouch")
    TObjectPtr<UAnimSequenceBase> CrouchWalkSequence;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Animation|Crouch",
        meta = (ClampMin = "1"))
    float CrouchWalkAnimationThreshold = 18.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Animation",
        meta = (ToolTip = "The Slot node must also be present in the AnimGraph."))
    FName AnimationSlotName = TEXT("DefaultSlot");

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Animation|Dodge",
        meta = (ClampMin = "0.1", ClampMax = "3.0"))
    float DodgeMontagePlayRate = 1.0f;

    /** Maximum age of a server cue that is still worth animating on arrival.
     * This is cosmetic; movement and stamina never depend on it.
     */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MistLand|Animation|Dodge",
        meta = (ClampMin = "0.1", ClampMax = "2.0"))
    float MaxDodgeMontageCueAge = 0.75f;

private:
    /** Prevent double playback even if the animation instance updates many
     * times during the same replicated dodge window.
     */
    int32 LastPlayedDodgeSequence = 0;

    UPROPERTY(Transient)
    TObjectPtr<UAnimMontage> ActiveCrouchMontage;

    UPROPERTY(Transient)
    TObjectPtr<UAnimSequenceBase> ActiveCrouchSequence;

    void ResetLocomotionState();
    void UpdateCrouchAnimation();
    void TryPlayDirectionalDodgeMontage(
        const FVector2D& CueDirection, float CueAgeSeconds);
};
