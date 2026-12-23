#include "MistLandLocomotionAnimInstance.h"

#include "MistLandExplorerCharacter.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "UObject/SoftObjectPath.h"
#include "GameFramework/CharacterMovementComponent.h"

void UMistLandLocomotionAnimInstance::NativeInitializeAnimation()
{
    Super::NativeInitializeAnimation();
    ResetLocomotionState();

    // Try to load default mannequin crouch animations if not assigned.
    if (!CrouchIdleSequence)
    {
        CrouchIdleSequence = TSoftObjectPtr<UAnimSequenceBase>(
            FSoftObjectPath(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Crouch/MM_Crouch_Idle.MM_Crouch_Idle"))
        ).LoadSynchronous();
    }
    if (!CrouchWalkSequence)
    {
        CrouchWalkSequence = TSoftObjectPtr<UAnimSequenceBase>(
            FSoftObjectPath(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Crouch/MM_Crouch_Walk_Fwd.MM_Crouch_Walk_Fwd"))
        ).LoadSynchronous();
    }
}

void UMistLandLocomotionAnimInstance::ResetLocomotionState()
{
    MistLandSpeed = 0.0f;
    MistLandForwardSpeed = 0.0f;
    MistLandRightSpeed = 0.0f;
    MistLandMoveDirectionDegrees = 0.0f;
    bMistLandIsMoving = false;
    bMistLandIsFalling = false;
    bMistLandIsSprinting = false;
    bMistLandIsCombatStrafing = false;
    bMistLandIsDodging = false;
    MistLandDodgeDirection = FVector2D::ZeroVector;
    bMistLandIsCrouching = false;
    bMistLandCrouchMoving = false;
    MistLandCrouchSpeed = 0.0f;
    MistLandCrouchBlendAlpha = 0.0f;
    LastPlayedDodgeSequence = 0;
    ActiveCrouchSequence = nullptr;
    ActiveCrouchMontage = nullptr;
}

void UMistLandLocomotionAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
    Super::NativeUpdateAnimation(DeltaSeconds);

    // AnimBP preview may have no owner. Never search for random world pawns.
    const AMistLandExplorerCharacter* Explorer =
        Cast<AMistLandExplorerCharacter>(TryGetPawnOwner());
    if (!IsValid(Explorer))
    {
        ResetLocomotionState();
        return;
    }

    const FVector Velocity = Explorer->GetVelocity();
    const FVector HorizontalVelocity(Velocity.X, Velocity.Y, 0.0f);
    MistLandSpeed = HorizontalVelocity.Size();
    MistLandForwardSpeed = FVector::DotProduct(
        Explorer->GetActorForwardVector(), HorizontalVelocity);
    MistLandRightSpeed = FVector::DotProduct(
        Explorer->GetActorRightVector(), HorizontalVelocity);
    MistLandMoveDirectionDegrees = MistLandSpeed > 3.0f
        ? FMath::RadiansToDegrees(
            FMath::Atan2(MistLandRightSpeed, MistLandForwardSpeed))
        : 0.0f;

    bMistLandIsMoving = MistLandSpeed > 5.0f;
    const UCharacterMovementComponent* Movement = Explorer->GetCharacterMovement();
    bMistLandIsFalling = Movement && Movement->IsFalling();
    bMistLandIsSprinting = Explorer->IsSprinting();
    bMistLandIsCombatStrafing = Explorer->IsCombatStrafingForAnimation();
    bMistLandIsDodging = Explorer->IsDodgingForAnimation();
    MistLandDodgeDirection = Explorer->GetDodgeDirectionForAnimation();
    bMistLandIsCrouching = Explorer->IsCrouchingForAnimation();
    MistLandCrouchSpeed = bMistLandIsCrouching ? MistLandSpeed : 0.0f;
    bMistLandCrouchMoving = bMistLandIsCrouching &&
        MistLandCrouchSpeed >= CrouchWalkAnimationThreshold;
    MistLandCrouchBlendAlpha = FMath::FInterpTo(
        MistLandCrouchBlendAlpha, bMistLandIsCrouching ? 1.0f : 0.0f,
        DeltaSeconds, 10.0f);

    UpdateCrouchAnimation();

    const int32 DodgeSequence = Explorer->GetDodgeSequenceForAnimation();
    if (DodgeSequence != 0 && DodgeSequence != LastPlayedDodgeSequence)
    {
        const float CueAge = Explorer->GetDodgeCueAgeSeconds();
        if (CueAge >= 0.0f)
        {
            // React to each server-accepted dodge, not the short, separately
            // replicated movement flag (which may have ended in transit).
            if (CueAge <= MaxDodgeMontageCueAge)
            {
                TryPlayDirectionalDodgeMontage(
                    Explorer->GetDodgeCueDirectionForAnimation(), CueAge);
            }
            // Consume even stale cues so joining a world does not play old
            // dodges later. No montage is retriggered each animation tick.
            LastPlayedDodgeSequence = DodgeSequence;
        }
    }
}

void UMistLandLocomotionAnimInstance::UpdateCrouchAnimation()
{
    const bool bShouldCrouchAnimate = bMistLandIsCrouching &&
        !bMistLandIsFalling && !bMistLandIsDodging;
    UAnimSequenceBase* SelectedSequence = nullptr;
    if (bShouldCrouchAnimate)
    {
        SelectedSequence = bMistLandCrouchMoving
            ? CrouchWalkSequence.Get() : CrouchIdleSequence.Get();
        if (!SelectedSequence)
        {
            // A single available crouch clip is better than an empty Slot.
            SelectedSequence = CrouchIdleSequence
                ? CrouchIdleSequence.Get() : CrouchWalkSequence.Get();
        }
    }

    if (SelectedSequence == ActiveCrouchSequence.Get() &&
        (!SelectedSequence || Montage_IsPlaying(ActiveCrouchMontage.Get())))
    {
        return;
    }

    if (ActiveCrouchMontage)
    {
        Montage_Stop(0.14f, ActiveCrouchMontage.Get());
        ActiveCrouchMontage = nullptr;
        ActiveCrouchSequence = nullptr;
    }

    if (!SelectedSequence || SelectedSequence->HasRootMotion())
    {
        return; // Never change physical crouch with root-motion animations.
    }

    // Loop while crouching. On changing idle/walk/standing, blend to the
    // new sequence; the native CharacterMovement remains authoritative.
    UAnimMontage* PlayingMontage = PlaySlotAnimationAsDynamicMontage(
        SelectedSequence, AnimationSlotName,
        0.14f, 0.14f, 1.0f, 1000, -1.0f, 0.0f);
    if (PlayingMontage)
    {
        ActiveCrouchSequence = SelectedSequence;
        ActiveCrouchMontage = PlayingMontage;
    }
}

void UMistLandLocomotionAnimInstance::TryPlayDirectionalDodgeMontage(
    const FVector2D& CueDirection, float CueAgeSeconds)
{
    UAnimMontage* SelectedMontage = nullptr;
    UAnimSequenceBase* SelectedSequence = nullptr;
    const float Forward = CueDirection.X;
    const float Right = CueDirection.Y;

    // Diagonal movement is unchanged; choose the montage from the
    // server-captured launch direction, not current replicated velocity.
    if (FMath::Abs(Right) > FMath::Abs(Forward))
    {
        SelectedMontage = Right >= 0.0f
            ? DodgeRightMontage.Get() : DodgeLeftMontage.Get();
        SelectedSequence = Right >= 0.0f
            ? DodgeRightSequence.Get() : DodgeLeftSequence.Get();
    }
    else
    {
        SelectedMontage = Forward >= 0.0f
            ? DodgeForwardMontage.Get() : DodgeBackwardMontage.Get();
        SelectedSequence = Forward >= 0.0f
            ? DodgeForwardSequence.Get() : DodgeBackwardSequence.Get();
    }

    if (!SelectedMontage)
    {
        if (!SelectedSequence || SelectedSequence->HasRootMotion())
        {
            return; // No compatible sequence: keep existing movement graph.
        }

        const float StartPosition = CueAgeSeconds * DodgeMontagePlayRate;
        if (StartPosition >= SelectedSequence->GetPlayLength() -
                KINDA_SMALL_NUMBER)
        {
            return;
        }

        // Use real sequence assets directly, saving the need to create a
        // separate Montage asset for each dodge direction in the Editor.
        PlaySlotAnimationAsDynamicMontage(SelectedSequence, AnimationSlotName,
            0.08f, 0.10f, DodgeMontagePlayRate, 1, -1.0f,
            StartPosition);
        return;
    }

    if (SelectedMontage->HasRootMotion())
    {
        UE_LOG(LogTemp, Warning,
            TEXT("MistLand: dodge montage '%s' has root motion; skipping."),
            *SelectedMontage->GetName());
        return;
    }

    // Start at the elapsed animation position to align remote players.
    // If the montage has already finished, do not play it from the start.
    const float StartPosition = CueAgeSeconds * DodgeMontagePlayRate;
    if (StartPosition >= SelectedMontage->GetPlayLength() - KINDA_SMALL_NUMBER)
    {
        return;
    }

    // Montage Slot must be wired to Output Pose in the corresponding AnimBP.
    Montage_Play(SelectedMontage, DodgeMontagePlayRate,
        EMontagePlayReturnType::MontageLength, StartPosition, false);
}
