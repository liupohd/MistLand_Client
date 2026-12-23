#include "MistLandExplorerCharacter.h"
#include "MistLandInventoryComponent.h"
#include "MistLandHealthComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Engine/SkeletalMesh.h"
#include "UObject/SoftObjectPath.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/GameStateBase.h"
#include "Kismet/GameplayStatics.h"

AMistLandExplorerCharacter::AMistLandExplorerCharacter()
{
    // Purely temporary preview resources from Epic's Third Person content pack.
    // Soft references keep the class compilable even before those assets are added.
    PreviewCharacterMesh = TSoftObjectPtr<USkeletalMesh>(
        FSoftObjectPath(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple")));
    // An optional MistLand AnimBP; without it the Manny ABP still works.
    PreviewCharacterAnimClass = TSoftClassPtr<UAnimInstance>(
        FSoftObjectPath(TEXT(
            "/Game/MistLand/Animations/ABP_MistLand_Locomotion.ABP_MistLand_Locomotion_C")));

    PrimaryActorTick.bCanEverTick = true;
    bReplicates = true;
    SetReplicateMovement(true);
    SetNetUpdateFrequency(30.0f);

    GetCapsuleComponent()->InitCapsuleSize(42.0f, 90.0f);

    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = false;
    bUseControllerRotationRoll = false;

    UCharacterMovementComponent* Movement = GetCharacterMovement();
    Movement->bOrientRotationToMovement = true;
    Movement->RotationRate = FRotator(0.0f, 780.0f, 0.0f);
    Movement->MaxWalkSpeed = JogSpeed;
    Movement->JumpZVelocity = 590.0f;
    Movement->AirControl = 0.45f;
    Movement->MaxAcceleration = 2800.0f;
    Movement->BrakingDecelerationWalking = 2600.0f;
    Movement->GroundFriction = 7.0f;
    Movement->bUseSeparateBrakingFriction = true;
    Movement->BrakingFriction = 7.0f;
    Movement->BrakingFrictionFactor = 1.0f;

    // C27: native crouch restored. Use Unreal prediction, capsule clearance
    // and replicated bIsCrouched; visual clips are selected by AnimInstance.
    Movement->GetNavAgentPropertiesRef().bCanCrouch = true;
    Movement->SetCrouchedHalfHeight(CrouchCapsuleHalfHeight);
    Movement->MaxWalkSpeedCrouched = CrouchMoveSpeed;

    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(RootComponent);
    CameraBoom->TargetArmLength = 365.0f;
    CameraBoom->SocketOffset = FVector(0.0f, 0.0f, 73.0f);
    CameraBoom->bDoCollisionTest = true;
    CameraBoom->bUsePawnControlRotation = true;
    CameraBoom->bEnableCameraLag = true;
    CameraBoom->CameraLagSpeed = 18.0f;
    CameraBoom->CameraLagMaxDistance = 45.0f;
    CameraBoom->bUseCameraLagSubstepping = true;
    CameraBoom->bEnableCameraRotationLag = false;

    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
    FollowCamera->bUsePawnControlRotation = false;
    FollowCamera->SetFieldOfView(NormalCameraFov);

    Inventory = CreateDefaultSubobject<UMistLandInventoryComponent>(TEXT("Inventory"));
}

void AMistLandExplorerCharacter::BeginPlay()
{
    Super::BeginPlay();

    // Cache the configured CharacterMovement defaults before the first dodge.
    // Do not overwrite customization in a future character Blueprint.
    if (const UCharacterMovementComponent* Movement = GetCharacterMovement())
    {
        NormalGroundFriction = Movement->GroundFriction;
        NormalBrakingFriction = Movement->BrakingFriction;
        NormalBrakingDecelerationWalking = Movement->BrakingDecelerationWalking;
        bDodgeMovementDefaultsCaptured = true;
    }
    if (CameraBoom)
    {
        // Blueprint camera settings remain the player's preferred free zoom.
        FreeCameraArmLength = FMath::Clamp(
            CameraBoom->TargetArmLength, CameraZoomMin, CameraZoomMax);
    }

    // Dedicated servers only simulate the character; they do not load preview visuals.
    if (GetNetMode() == NM_DedicatedServer)
    {
        return;
    }

    USkeletalMeshComponent* CharacterMeshComponent = GetMesh();
    if (!CharacterMeshComponent || CharacterMeshComponent->GetSkeletalMeshAsset())
    {
        // Leave any already configured real character / future MetaHuman untouched.
        return;
    }

    USkeletalMesh* TemporaryMesh = PreviewCharacterMesh.LoadSynchronous();
    if (!TemporaryMesh)
    {
        // Legacy Third Person pack: use the former SKM_Manny asset path.
        TemporaryMesh = TSoftObjectPtr<USkeletalMesh>(
            FSoftObjectPath(TEXT(
                "/Game/Characters/Mannequins/Meshes/SKM_Manny.SKM_Manny")))
            .LoadSynchronous();
    }
    if (!TemporaryMesh)
    {
        UE_LOG(LogTemp, Warning,
            TEXT("MistLand: SKM_Manny_Simple ausente. Verifique Characters/Mannequins/Meshes."));
        return;
    }

    CharacterMeshComponent->SetSkeletalMeshAsset(TemporaryMesh);
    CharacterMeshComponent->SetRelativeLocationAndRotation(
        FVector(0.0f, 0.0f, -89.0f), FRotator(0.0f, -90.0f, 0.0f));

    if (!CharacterMeshComponent->GetAnimClass())
    {
        if (UClass* TemporaryAnimClass = PreviewCharacterAnimClass.LoadSynchronous())
        {
            CharacterMeshComponent->SetAnimInstanceClass(TemporaryAnimClass);
        }
        else
        {
            // Use the Manny AnimBP so the character has a proper standing pose.
            UClass* DefaultAnimClass = TSoftClassPtr<UAnimInstance>(
                FSoftObjectPath(TEXT(
                    "/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed.ABP_Unarmed_C"))
                ).LoadSynchronous();
            if (DefaultAnimClass)
            {
                CharacterMeshComponent->SetAnimInstanceClass(DefaultAnimClass);
            }
            else
            {
                UClass* LegacyAnimClass = TSoftClassPtr<UAnimInstance>(
                    FSoftObjectPath(TEXT(
                        "/Game/Characters/Mannequins/Animations/ABP_Manny.ABP_Manny_C"))
                    ).LoadSynchronous();
                if (LegacyAnimClass)
                {
                    CharacterMeshComponent->SetAnimInstanceClass(LegacyAnimClass);
                }
                else
                {
                    UE_LOG(LogTemp, Warning,
                        TEXT("MistLand: nenhuma AnimBP do Manny encontrada."));
                }
            }
        }
    }
}

void AMistLandExplorerCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (DeltaSeconds <= 0.0f)
    {
        return;
    }

    if (IsLocallyControlled() && FollowCamera)
    {
        const bool bRunningLocally = (bIsSprinting || bLocalSprintHeld)
            && !bIsCrouched && !GetCharacterMovement()->bWantsToCrouch
            && CurrentStamina > KINDA_SMALL_NUMBER
            && GetVelocity().SizeSquared2D() > FMath::Square(50.0f);
        // Smooth only the local camera; collision/crouch is native and replicated.
        const float TargetSocketHeight = bIsCrouched
            ? CrouchCameraSocketHeight : 73.0f;
        CameraBoom->SocketOffset.Z = FMath::FInterpTo(
            CameraBoom->SocketOffset.Z, TargetSocketHeight,
            DeltaSeconds, CrouchCameraBlendSpeed);

        // Keep the mesh feet on the ground when the capsule shrinks.
        if (USkeletalMeshComponent* MeshComp = GetMesh())
        {
            const float NormalMeshZ = -89.0f;
            const float CrouchMeshZ = -55.0f;
            const float TargetMeshZ = bIsCrouched ? CrouchMeshZ : NormalMeshZ;
            FVector MeshLoc = MeshComp->GetRelativeLocation();
            MeshLoc.Z = FMath::FInterpTo(MeshLoc.Z, TargetMeshZ, DeltaSeconds, 12.0f);
            MeshComp->SetRelativeLocation(MeshLoc);

            // Mesh Z is adjusted above. Animation will come from AnimBP later.
        }

        // Target selection is local; movement strafe intent is synchronized,
        // but a lock-on actor is NEVER accepted as proof of a valid combat hit.
        if (bLocalCombatLockRequested)
        {
            AActor* Target = GetLockedCombatTarget();
            const float DropDistance = TargetLockMaxDistance * 1.15f;
            if (!Target || !Target->ActorHasTag(CombatTargetTag) ||
                FVector::DistSquared(GetActorLocation(), Target->GetActorLocation()) >
                    FMath::Square(DropDistance))
            {
                SetLockedCombatTarget(nullptr);
            }
            else
            {
                TargetLockVisibilityElapsed += DeltaSeconds;
                if (TargetLockVisibilityElapsed >= TargetLockVisibilityInterval)
                {
                    const float SampleDuration = TargetLockVisibilityElapsed;
                    TargetLockVisibilityElapsed = 0.0f;
                    if (HasCombatTargetLineOfSight(Target))
                    {
                        TargetLockOcclusionElapsed = 0.0f;
                    }
                    else
                    {
                        TargetLockOcclusionElapsed += SampleDuration;
                        if (TargetLockOcclusionElapsed >=
                            TargetLockOcclusionGraceSeconds)
                        {
                            SetLockedCombatTarget(nullptr);
                        }
                    }
                }

                if (GetLockedCombatTarget() == Target)
                {
                    if (AController* OwningController = GetController())
                    {
                        const FVector AimPoint = Target->GetActorLocation() +
                            FVector(0.0f, 0.0f, TargetLockAimHeight);
                        const FVector ToTarget =
                            AimPoint - FollowCamera->GetComponentLocation();
                        if (!ToTarget.IsNearlyZero())
                        {
                            FRotator AimRotation = FMath::RInterpTo(
                                GetControlRotation(), ToTarget.Rotation(),
                                DeltaSeconds, TargetLockCameraBlendSpeed);
                            AimRotation.Pitch = FMath::Clamp(
                                FRotator::NormalizeAxis(AimRotation.Pitch),
                                -68.0f, 52.0f);
                            AimRotation.Roll = 0.0f;
                            OwningController->SetControlRotation(AimRotation);
                        }
                    }
                }
            }
        }

        // The target may have disappeared or become occluded above. Evaluate
        // framing after validation so losing the lock restores free-camera UX.
        AActor* FramingTarget = bLocalCombatLockRequested
            ? GetLockedCombatTarget() : nullptr;
        const bool bHasLock = FramingTarget != nullptr;
        const float TargetFov = bRunningLocally ? SprintCameraFov
            : (bHasLock ? TargetLockCameraFov : NormalCameraFov);
        FollowCamera->SetFieldOfView(FMath::FInterpTo(
            FollowCamera->FieldOfView, TargetFov, DeltaSeconds,
            TargetLockCameraTransitionSpeed));

        if (CameraBoom)
        {
            // A small shoulder shift keeps the pawn and target separated
            // visually. Spring arm's native collision adjustment stays active.
            const float DesiredShoulderOffset =
                bHasLock ? TargetLockShoulderOffset : 0.0f;
            CameraBoom->SocketOffset.Y = FMath::FInterpTo(
                CameraBoom->SocketOffset.Y, DesiredShoulderOffset,
                DeltaSeconds, TargetLockCameraTransitionSpeed);

            if (bHasLock)
            {
                bCombatCameraFramingActive = true;
                // Closer target => visibly closer camera. Manual wheel zoom
                // remains an additive override while the lock is active.
                const float DesiredArmLength =
                    GetCombatCameraDesiredArmLength(FramingTarget);
                CameraBoom->TargetArmLength = FMath::FInterpTo(
                    CameraBoom->TargetArmLength, DesiredArmLength,
                    DeltaSeconds, TargetLockCameraTransitionSpeed);
            }
            else if (bCombatCameraFramingActive)
            {
                CameraBoom->TargetArmLength = FMath::FInterpTo(
                    CameraBoom->TargetArmLength, FreeCameraArmLength,
                    DeltaSeconds, TargetLockCameraTransitionSpeed);
                if (FMath::IsNearlyEqual(
                    CameraBoom->TargetArmLength, FreeCameraArmLength, 1.0f))
                {
                    CameraBoom->TargetArmLength = FreeCameraArmLength;
                    bCombatCameraFramingActive = false;
                }
            }
        }
    }

    if (!HasAuthority())
    {
        return;
    }

    const float Now = GetWorld()->GetTimeSeconds();
    if (bDodgeTravelActive && Now >= DodgeTravelEndTime)
    {
        bDodgeTravelActive = false;
        ApplyDodgeMovementSettings();
    }

    const UCharacterMovementComponent* Movement = GetCharacterMovement();
    const bool bMoving = GetVelocity().SizeSquared2D() > FMath::Square(20.0f);
    const bool bMaySprint = bSprintRequested && Movement->IsMovingOnGround()
        && !bDodgeTravelActive && !bIsCrouched && !Movement->bWantsToCrouch
        && bMoving && CurrentStamina > 0.0f;

    if (bMaySprint)
    {
        CurrentStamina = FMath::Max(
            0.0f, CurrentStamina - SprintCostPerSecond * DeltaSeconds);
        LastStaminaSpendTime = Now;

        if (CurrentStamina <= 0.0f)
        {
            // Require release + another press; do not flicker sprint after regeneration.
            bSprintRequested = false;
        }
    }
    else if (Now - LastStaminaSpendTime >= StaminaRegenDelay)
    {
        CurrentStamina = FMath::Min(
            MaxStamina, CurrentStamina + StaminaRegenPerSecond * DeltaSeconds);
    }

    const bool bNextSprinting = bMaySprint && CurrentStamina > 0.0f;
    if (bIsSprinting != bNextSprinting)
    {
        bIsSprinting = bNextSprinting;
        ApplyMovementSpeed();
    }
}

void AMistLandExplorerCharacter::ToggleCrouch()
{
    if (!IsLocallyControlled() && !HasAuthority())
    {
        return;
    }

    UCharacterMovementComponent* Movement = GetCharacterMovement();
    if (!Movement || !Movement->CanEverCrouch())
    {
        return;
    }

    // Crouch cannot be queued during the brief committed dodge.
    if (bDodgeTravelActive)
    {
        return;
    }

    // bWantsToCrouch includes the prediction frame before capsule changes.
    if (bIsCrouched || Movement->bWantsToCrouch)
    {
        UnCrouch(); // Engine verifies clearance under low ceilings.
    }
    else if (Movement->IsMovingOnGround())
    {
        // Stop sprint on entry; native crouch speed governs actual movement.
        SetSprintRequested(false);
        Crouch();
    }
}

void AMistLandExplorerCharacter::SetSprintRequested(bool bRequested)
{
    if (IsLocallyControlled())
    {
        bLocalSprintHeld = bRequested;
    }

    if (HasAuthority())
    {
        bSprintRequested = bRequested;
    }
    else if (IsLocallyControlled())
    {
        ServerSetSprintRequested(bRequested);
    }
}

void AMistLandExplorerCharacter::ServerSetSprintRequested_Implementation(bool bRequested)
{
    bSprintRequested = bRequested;
}

void AMistLandExplorerCharacter::RequestDodge(const FVector& DesiredWorldDirection)
{
    if (HasAuthority())
    {
        PerformDodgeOnServer(DesiredWorldDirection);
    }
    else if (IsLocallyControlled())
    {
        ServerRequestDodge(DesiredWorldDirection);
    }
}

void AMistLandExplorerCharacter::ServerRequestDodge_Implementation(FVector DesiredWorldDirection)
{
    PerformDodgeOnServer(DesiredWorldDirection);
}

void AMistLandExplorerCharacter::PerformDodgeOnServer(const FVector& DesiredWorldDirection)
{
    if (!HasAuthority() || !GetCharacterMovement()->IsMovingOnGround()
        || bDodgeTravelActive || bIsCrouched ||
        GetCharacterMovement()->bWantsToCrouch ||
        CurrentStamina < DodgeStaminaCost || DesiredWorldDirection.ContainsNaN())
    {
        return;
    }

    const float Now = GetWorld()->GetTimeSeconds();
    if (Now - LastDodgeTime < DodgeCooldown)
    {
        return;
    }

    // The owning player chooses the direction. The server controls impulse,
    // cooldown, stamina cost, and the allowed horizontal plane.
    FVector Direction = DesiredWorldDirection.GetSafeNormal2D();
    if (Direction.IsNearlyZero())
    {
        Direction = GetActorForwardVector().GetSafeNormal2D();
    }

    if (Direction.IsNearlyZero())
    {
        return;
    }

    CurrentStamina = FMath::Max(0.0f, CurrentStamina - DodgeStaminaCost);
    LastStaminaSpendTime = Now;
    LastDodgeTime = Now;
    bSprintRequested = false;
    if (bIsSprinting)
    {
        bIsSprinting = false;
        ApplyMovementSpeed();
    }

    // Keep the speed for a short, bounded travel window. Without the
    // temporary braking profile, CharacterMovement decelerates the launch
    // almost immediately on flat ground; simply raising the impulse is not
    // sufficient to extend the dodge consistently.
    // Write a stable animation cue from the server-accepted launch vector.
    // A client must not infer its montage from the previous frame's speed.
    const FVector2D LocalDodgeDirection(
        FVector::DotProduct(GetActorForwardVector(), Direction),
        FVector::DotProduct(GetActorRightVector(), Direction));
    DodgeAnimationCue.LocalDirection = LocalDodgeDirection.GetSafeNormal();
    // Stamp the server-authoritative event, not the client's receipt time.
    const AGameStateBase* ServerGameState =
        GetWorld()->GetGameState<AGameStateBase>();
    DodgeAnimationCue.ServerStartTimeSeconds = ServerGameState
        ? static_cast<float>(ServerGameState->GetServerWorldTimeSeconds())
        : GetWorld()->GetTimeSeconds();
    ++DodgeAnimationCue.Sequence;

    bDodgeTravelActive = true;
    DodgeTravelEndTime = Now + DodgeTravelDuration;
    ApplyDodgeMovementSettings();
    LaunchCharacter(Direction * DodgeImpulse, true, false);
    // Prioritize the brief visual event for replication. It remains a
    // property and does not add an unreliable multicast or a combat RPC.
    ForceNetUpdate();
}

void AMistLandExplorerCharacter::OnRep_DodgeTravel()
{
    ApplyDodgeMovementSettings();
}

void AMistLandExplorerCharacter::ApplyDodgeMovementSettings()
{
    UCharacterMovementComponent* Movement = GetCharacterMovement();
    if (!Movement)
    {
        return;
    }
    if (!bDodgeMovementDefaultsCaptured)
    {
        NormalGroundFriction = Movement->GroundFriction;
        NormalBrakingFriction = Movement->BrakingFriction;
        NormalBrakingDecelerationWalking = Movement->BrakingDecelerationWalking;
        bDodgeMovementDefaultsCaptured = true;
    }

    // Uses the existing physics collision and Unreal movement replication.
    // Zero friction/deceleration is limited strictly to the dodge window.
    Movement->GroundFriction =
        bDodgeTravelActive ? 0.0f : NormalGroundFriction;
    Movement->BrakingFriction =
        bDodgeTravelActive ? 0.0f : NormalBrakingFriction;
    Movement->BrakingDecelerationWalking =
        bDodgeTravelActive ? 0.0f : NormalBrakingDecelerationWalking;
    ApplyMovementSpeed();
}

void AMistLandExplorerCharacter::ApplyMovementSpeed()
{
    GetCharacterMovement()->MaxWalkSpeed = bDodgeTravelActive
        ? FMath::Max(DodgeImpulse, JogSpeed)
        : (bIsSprinting ? SprintSpeed : JogSpeed);
}

void AMistLandExplorerCharacter::OnRep_Sprinting()
{
    ApplyMovementSpeed();
}

float AMistLandExplorerCharacter::GetHorizontalSpeedForAnimation() const
{
    return GetVelocity().Size2D();
}

FVector2D AMistLandExplorerCharacter::GetDodgeDirectionForAnimation() const
{
    // Recorded when the authoritative dodge starts, not re-evaluated from
    // changing velocity or actor yaw during the 0.26s travel window.
    return bDodgeTravelActive
        ? DodgeAnimationCue.LocalDirection
        : FVector2D::ZeroVector;
}

float AMistLandExplorerCharacter::GetDodgeCueAgeSeconds() const
{
    if (DodgeAnimationCue.Sequence == 0 ||
        DodgeAnimationCue.ServerStartTimeSeconds < 0.0f || !GetWorld())
    {
        return -1.0f;
    }

    // GameStateBase exposes a synchronized server clock on clients.
    // Do not guess elapsed time from the local frame or the movement flag.
    const AGameStateBase* GameState =
        GetWorld()->GetGameState<AGameStateBase>();
    if (!GameState)
    {
        return -1.0f; // Wait for GameState instead of playing a stale cue.
    }

    return FMath::Max(0.0f,
        static_cast<float>(GameState->GetServerWorldTimeSeconds()) -
            DodgeAnimationCue.ServerStartTimeSeconds);
}

float AMistLandExplorerCharacter::GetStaminaFraction() const
{
    return MaxStamina > 0.0f
        ? FMath::Clamp(CurrentStamina / MaxStamina, 0.0f, 1.0f)
        : 0.0f;
}

void AMistLandExplorerCharacter::GetLifetimeReplicatedProps(
    TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(AMistLandExplorerCharacter, CurrentStamina, COND_OwnerOnly);
    DOREPLIFETIME(AMistLandExplorerCharacter, bIsSprinting);
    DOREPLIFETIME(AMistLandExplorerCharacter, bCombatStrafing);
    DOREPLIFETIME(AMistLandExplorerCharacter, bDodgeTravelActive);
    DOREPLIFETIME(AMistLandExplorerCharacter, DodgeAnimationCue);
}

AActor* AMistLandExplorerCharacter::GetLockedCombatTarget() const
{
    AActor* Target = LockedCombatTarget.Get();
    return IsValid(Target) ? Target : nullptr;
}

bool AMistLandExplorerCharacter::HasCombatTargetLineOfSight(AActor* Candidate) const
{
    if (!IsValid(Candidate) || !FollowCamera || !GetWorld())
    {
        return false;
    }
    const FVector CameraLocation = FollowCamera->GetComponentLocation();
    const FVector AimPoint = Candidate->GetActorLocation() +
        FVector(0.0f, 0.0f, TargetLockAimHeight);
    FCollisionQueryParams Params(
        SCENE_QUERY_STAT(MistLandCombatTargetLock), false, this);
    FHitResult Hit;
    // An actor with no Visibility collision can still be tagged as a marker;
    // its target point is reachable when no geometry obstructs the trace.
    return !GetWorld()->LineTraceSingleByChannel(
        Hit, CameraLocation, AimPoint, ECC_Visibility, Params) ||
        Hit.GetActor() == Candidate;
}

bool AMistLandExplorerCharacter::IsSelectableCombatTarget(AActor* Candidate) const
{
    return IsValid(Candidate) && Candidate != this && FollowCamera &&
        Candidate->ActorHasTag(CombatTargetTag) &&
        FVector::DistSquared(GetActorLocation(), Candidate->GetActorLocation()) <=
            FMath::Square(TargetLockMaxDistance) &&
        HasCombatTargetLineOfSight(Candidate);
}

void AMistLandExplorerCharacter::ApplyCombatStrafeMovement()
{
    if (UCharacterMovementComponent* Movement = GetCharacterMovement())
    {
        // Controller yaw is already synchronized through Unreal's native
        // Character/PlayerController networking. Server receives only an
        // intent to strafe, NOT the client-selected target identity.
        Movement->bOrientRotationToMovement = !bCombatStrafing;
        Movement->bUseControllerDesiredRotation = bCombatStrafing;
    }
}

void AMistLandExplorerCharacter::OnRep_CombatStrafing()
{
    ApplyCombatStrafeMovement();
}

void AMistLandExplorerCharacter::ServerSetCombatStrafeRequested_Implementation(
    bool bRequested)
{
    // This changes facing behavior only, never damage, target eligibility,
    // ability access, or any character resource.
    bCombatStrafing = bRequested;
    ApplyCombatStrafeMovement();
}

void AMistLandExplorerCharacter::SetCombatStrafeRequested(bool bRequested)
{
    if (!IsLocallyControlled())
    {
        return;
    }
    // Predict locally, matching the toggle-based server state.
    bCombatStrafing = bRequested;
    ApplyCombatStrafeMovement();
    if (!HasAuthority())
    {
        ServerSetCombatStrafeRequested(bRequested);
    }
}

void AMistLandExplorerCharacter::SetLockedCombatTarget(AActor* NewTarget)
{
    if (!IsLocallyControlled())
    {
        return;
    }
    if (GetLockedCombatTarget() == NewTarget &&
        bLocalCombatLockRequested == (NewTarget != nullptr))
    {
        return;
    }
    // Preserve manual zoom when cycling targets, reset only on entering
    // or leaving combat lock. Free-camera zoom is never modified by lock.
    if (!bLocalCombatLockRequested || !NewTarget)
    {
        LockedCameraZoomOffset = 0.0f;
    }
    LockedCombatTarget = NewTarget;
    bLocalCombatLockRequested = NewTarget != nullptr;
    TargetLockVisibilityElapsed = 0.0f;
    TargetLockOcclusionElapsed = 0.0f;
    SetCombatStrafeRequested(bLocalCombatLockRequested);
    OnLocalCombatTargetChanged(NewTarget);
}

void AMistLandExplorerCharacter::ToggleCombatTargetLock()
{
    if (!IsLocallyControlled() || !FollowCamera || !GetWorld())
    {
        return;
    }
    if (bLocalCombatLockRequested)
    {
        SetLockedCombatTarget(nullptr);
        return;
    }

    TArray<AActor*> Candidates;
    UGameplayStatics::GetAllActorsWithTag(this, CombatTargetTag, Candidates);
    const FVector CameraLocation = FollowCamera->GetComponentLocation();
    const FVector CameraForward = FollowCamera->GetForwardVector();
    const float MinAimDot = FMath::Cos(
        FMath::DegreesToRadians(TargetLockMaxAngleDegrees));

    AActor* BestCandidate = nullptr;
    float BestScore = -BIG_NUMBER;
    for (AActor* Candidate : Candidates)
    {
        if (!IsSelectableCombatTarget(Candidate))
        {
            continue;
        }

        const FVector ToTarget = (
            Candidate->GetActorLocation() +
            FVector(0.0f, 0.0f, TargetLockAimHeight) - CameraLocation
            ).GetSafeNormal();
        const float AimDot = FVector::DotProduct(CameraForward, ToTarget);
        if (ToTarget.IsNearlyZero() || AimDot < MinAimDot)
        {
            continue;
        }

        const float DistanceFraction =
            FVector::Dist(GetActorLocation(), Candidate->GetActorLocation()) /
            FMath::Max(TargetLockMaxDistance, 1.0f);
        const float Score = AimDot * 2.0f - DistanceFraction * 0.3f;
        if (Score > BestScore)
        {
            BestScore = Score;
            BestCandidate = Candidate;
        }
    }

    if (BestCandidate)
    {
        SetLockedCombatTarget(BestCandidate);
    }
}

void AMistLandExplorerCharacter::CycleCombatTarget(int32 Direction)
{
    if (!IsLocallyControlled() || !FollowCamera || !GetWorld() ||
        !bLocalCombatLockRequested || Direction == 0)
    {
        return;
    }
    AActor* CurrentTarget = GetLockedCombatTarget();
    if (!CurrentTarget)
    {
        SetLockedCombatTarget(nullptr);
        return;
    }

    TArray<AActor*> Candidates;
    UGameplayStatics::GetAllActorsWithTag(this, CombatTargetTag, Candidates);
    const FVector CameraLocation = FollowCamera->GetComponentLocation();
    const FVector CameraForward = FollowCamera->GetForwardVector();
    const FVector CameraRight = FollowCamera->GetRightVector();

    const auto SignedAngle = [&](const FVector& WorldPoint)
    {
        const FVector DirectionToPoint = (
            WorldPoint + FVector(0.0f, 0.0f, TargetLockAimHeight) -
            CameraLocation).GetSafeNormal();
        return FMath::RadiansToDegrees(FMath::Atan2(
            FVector::DotProduct(CameraRight, DirectionToPoint),
            FVector::DotProduct(CameraForward, DirectionToPoint)));
    };
    const float CurrentAngle = SignedAngle(CurrentTarget->GetActorLocation());
    const float PositiveDirection = Direction > 0 ? 1.0f : -1.0f;

    AActor* BestCandidate = nullptr;
    float BestDistanceInDegrees = BIG_NUMBER;
    for (AActor* Candidate : Candidates)
    {
        if (Candidate == CurrentTarget || !IsSelectableCombatTarget(Candidate))
        {
            continue;
        }
        const float CandidateAngle = SignedAngle(Candidate->GetActorLocation());
        // Keep selection within the viewable combat hemisphere.
        if (FMath::Abs(CandidateAngle) > 85.0f)
        {
            continue;
        }

        float Delta = FMath::FindDeltaAngleDegrees(
            CurrentAngle, CandidateAngle) * PositiveDirection;
        if (Delta <= 1.0f)
        {
            Delta += 360.0f; // cycle around when no actor remains on that side
        }
        if (Delta < BestDistanceInDegrees)
        {
            BestDistanceInDegrees = Delta;
            BestCandidate = Candidate;
        }
    }

    if (BestCandidate)
    {
        SetLockedCombatTarget(BestCandidate);
    }
}

void AMistLandExplorerCharacter::PreviewCombatSlotInput(int32 SlotIndex)
{
    if (!IsLocallyControlled() || SlotIndex < 0 || SlotIndex > 5)
    {
        return;
    }

    // Slot 0 is the free basic attack (no lock required).
    if (SlotIndex == 0)
    {
        ServerRequestBasicAttack(nullptr);
    }

    OnLocalCombatSlotPreview(SlotIndex, GetLockedCombatTarget());
}

void AMistLandExplorerCharacter::ServerRequestBasicAttack_Implementation(AActor* RequestedTarget)
{
    if (!HasAuthority())
    {
        return;
    }

    // Find the best target in front of the character (free aim).
    AActor* BestTarget = RequestedTarget;
    if (!BestTarget)
    {
        float BestDist = BasicAttackRange;
        TArray<AActor*> Candidates;
        UGameplayStatics::GetAllActorsWithTag(GetWorld(), CombatTargetTag, Candidates);
        const FVector Forward = GetActorForwardVector();
        for (AActor* Candidate : Candidates)
        {
            if (!IsValid(Candidate)) continue;
            const FVector ToTarget = Candidate->GetActorLocation() - GetActorLocation();
            const float Dist = ToTarget.Size();
            if (Dist > BasicAttackRange) continue;
            const float Dot = FVector::DotProduct(Forward, ToTarget.GetSafeNormal());
            if (Dot < 0.3f) continue; // Must be roughly in front
            if (Dist < BestDist)
            {
                BestDist = Dist;
                BestTarget = Candidate;
            }
        }
    }

    if (!BestTarget)
    {
        return;
    }

    if (UMistLandHealthComponent* Health = BestTarget->FindComponentByClass<UMistLandHealthComponent>())
    {
        const float Dealt = Health->ApplyDamage(BasicAttackDamage, this);
        UE_LOG(LogTemp, Display, TEXT("MistLand Attack: dealt %.1f to %s (remaining: %.1f)"),
            Dealt, *BestTarget->GetName(), Health->GetCurrentHealth());
    }

    // Visual punch: scale the target briefly when hit.
    if (UStaticMeshComponent* TargetMesh = BestTarget->FindComponentByClass<UStaticMeshComponent>())
    {
        TargetMesh->SetWorldScale3D(FVector(1.3f));
        // Reset scale after a short delay via a timer on the target.
        FTimerHandle Timer;
        BestTarget->GetWorld()->GetTimerManager().SetTimer(Timer, [TargetMesh]()
        {
            if (IsValid(TargetMesh))
            {
                TargetMesh->SetWorldScale3D(FVector(1.0f));
            }
        }, 0.12f, false);
    }
}

float AMistLandExplorerCharacter::GetCombatCameraDesiredArmLength(
    const AActor* Target) const
{
    if (!IsValid(Target))
    {
        return FreeCameraArmLength;
    }

    const float TargetDistance = FVector::Dist(
        GetActorLocation(), Target->GetActorLocation());
    const float ProximityZoomIn = FMath::Clamp(
        (TargetLockCloseReferenceDistance - TargetDistance) *
            TargetLockProximityZoomFactor,
        0.0f, TargetLockMaximumProximityZoomIn);

    // The player's manual lock-on offset is independent of the automatic
    // proximity framing and of their exploration zoom preference.
    return FMath::Clamp(
        FreeCameraArmLength - ProximityZoomIn + LockedCameraZoomOffset,
        TargetLockCameraMinArmLength, CameraZoomMax);
}

void AMistLandExplorerCharacter::AdjustCameraZoom(float AxisValue)
{
    if (!IsLocallyControlled() || !CameraBoom || FMath::IsNearlyZero(AxisValue))
    {
        return;
    }

    if (AActor* LockedTarget = GetLockedCombatTarget())
    {
        // Wheel input changes the effective lock-on zoom immediately even if
        // the automatic proximity framing has already reached a clamp.
        const float CurrentDesired = GetCombatCameraDesiredArmLength(LockedTarget);
        const float NextDesired = FMath::Clamp(
            CurrentDesired - AxisValue * 48.0f,
            TargetLockCameraMinArmLength, CameraZoomMax);
        LockedCameraZoomOffset += NextDesired - CurrentDesired;
        return;
    }

    // Outside lock-on, preserve the exploration zoom (including during the
    // smooth return after unlocking).
    const float CurrentUserZoom = bCombatCameraFramingActive
        ? FreeCameraArmLength : CameraBoom->TargetArmLength;
    FreeCameraArmLength = FMath::Clamp(
        CurrentUserZoom - AxisValue * 48.0f, CameraZoomMin, CameraZoomMax);
    if (!bCombatCameraFramingActive)
    {
        CameraBoom->TargetArmLength = FreeCameraArmLength;
    }
}
