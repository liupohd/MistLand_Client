#include "MistLandLocomotionAnimInstance.h"

#include "MistLandExplorerCharacter.h"
#include "Animation/AnimMontage.h"
#include "GameFramework/CharacterMovementComponent.h"

void UMistLandLocomotionAnimInstance::NativeInitializeAnimation()
{
    Super::NativeInitializeAnimation();
    ResetLocomotionState();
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
    LastPlayedDodgeSequence = 0;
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

void UMistLandLocomotionAnimInstance::TryPlayDirectionalDodgeMontage(
    const FVector2D& CueDirection, float CueAgeSeconds)
{
    UAnimMontage* SelectedMontage = nullptr;
    const float Forward = CueDirection.X;
    const float Right = CueDirection.Y;

    // Diagonal movement is unchanged; choose the montage from the
    // server-captured launch direction, not current replicated velocity.
    if (FMath::Abs(Right) > FMath::Abs(Forward))
    {
        SelectedMontage = Right >= 0.0f
            ? DodgeRightMontage.Get() : DodgeLeftMontage.Get();
    }
    else
    {
        SelectedMontage = Forward >= 0.0f
            ? DodgeForwardMontage.Get() : DodgeBackwardMontage.Get();
    }

    if (!SelectedMontage)
    {
        return; // No installed asset: keep the existing movement graph.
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
