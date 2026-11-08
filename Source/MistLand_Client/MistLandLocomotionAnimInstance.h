#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "MistLandLocomotionAnimInstance.generated.h"

class UAnimMontage;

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
    void ResetLocomotionState();
    void TryPlayDirectionalDodgeMontage(
        const FVector2D& CueDirection, float CueAgeSeconds);
};
