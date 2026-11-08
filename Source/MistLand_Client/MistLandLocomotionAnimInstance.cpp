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
    if (bMistLandIsDodging && DodgeSequence != LastPlayedDodgeSequence)
    {
        // Both the move direction and the counter came from one replicated
        // server cue. If the cue arrives after the travel flag, it still
        // fires exactly once when the two are available in this frame.
        TryPlayDirectionalDodgeMontage();
        LastPlayedDodgeSequence = DodgeSequence;
    }
}

void UMistLandLocomotionAnimInstance::TryPlayDirectionalDodgeMontage()
{
    UAnimMontage* SelectedMontage = nullptr;
    const float Forward = MistLandDodgeDirection.X;
    const float Right = MistLandDodgeDirection.Y;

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

    // Montage Slot must be wired to Output Pose in the corresponding AnimBP.
    Montage_Play(SelectedMontage, DodgeMontagePlayRate,
        EMontagePlayReturnType::MontageLength, 0.0f, false);
}
