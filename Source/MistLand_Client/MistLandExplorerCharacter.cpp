#include "MistLandExplorerCharacter.h"

#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Engine/SkeletalMesh.h"
#include "UObject/SoftObjectPath.h"
#include "Net/UnrealNetwork.h"

AMistLandExplorerCharacter::AMistLandExplorerCharacter()
{
    // Purely temporary preview resources from Epic's Third Person content pack.
    // Soft references keep the class compilable even before those assets are added.
    PreviewCharacterMesh = TSoftObjectPtr<USkeletalMesh>(
        FSoftObjectPath(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple")));
    PreviewCharacterAnimClass = TSoftClassPtr<UAnimInstance>(
        FSoftObjectPath(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed.ABP_Unarmed_C")));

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

    // Native crouch: capsule clearance and network prediction are handled by
    // CharacterMovement, not a custom RPC or a second movement component.
    // Crouch is intentionally paused until compatible crouch animations exist.
    // Keep all tuning and code for future reactivation.
    Movement->GetNavAgentPropertiesRef().bCanCrouch = false;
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
}

void AMistLandExplorerCharacter::BeginPlay()
{
    Super::BeginPlay();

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
            // Older Third Person packs use ABP_Manny under Animations.
            // Keep a fallback for legacy installations.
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
                    TEXT("MistLand: ABP_Unarmed/ABP_Manny nao encontrado. Verifique Anims/Unarmed."));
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
        const float TargetFov = bRunningLocally ? SprintCameraFov : NormalCameraFov;
        FollowCamera->SetFieldOfView(FMath::FInterpTo(
            FollowCamera->FieldOfView, TargetFov, DeltaSeconds, 7.0f));

        // Smooth only the local camera; collision/crouch is native and replicated.
        const float TargetSocketHeight = bIsCrouched
            ? CrouchCameraSocketHeight : 73.0f;
        CameraBoom->SocketOffset.Z = FMath::FInterpTo(
            CameraBoom->SocketOffset.Z, TargetSocketHeight,
            DeltaSeconds, CrouchCameraBlendSpeed);
    }

    if (!HasAuthority())
    {
        return;
    }

    const float Now = GetWorld()->GetTimeSeconds();
    const UCharacterMovementComponent* Movement = GetCharacterMovement();
    const bool bMoving = GetVelocity().SizeSquared2D() > FMath::Square(20.0f);
    const bool bMaySprint = bSprintRequested && Movement->IsMovingOnGround()
        && !bIsCrouched && !Movement->bWantsToCrouch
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
    // Temporarily disabled: C/Ctrl/gamepad must not change camera or capsule.
    // Retain this method for the future crouch + slide + stealth integration.
    if (!GetCharacterMovement()->CanEverCrouch())
    {
        return;
    }

    if (!IsLocallyControlled() && !HasAuthority())
    {
        return;
    }

    UCharacterMovementComponent* Movement = GetCharacterMovement();
    if (!Movement)
    {
        return;
    }

    // bWantsToCrouch also covers the frame before the capsule shrinks.
    if (bIsCrouched || Movement->bWantsToCrouch)
    {
        UnCrouch(); // Safe under low ceilings: the engine checks room to stand.
    }
    else if (Movement->IsMovingOnGround())
    {
        Crouch(); // Uses CharacterMovement's built-in saved move / replication.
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
        || bIsCrouched || GetCharacterMovement()->bWantsToCrouch
        || CurrentStamina < DodgeStaminaCost || DesiredWorldDirection.ContainsNaN())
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

    LaunchCharacter(Direction * DodgeImpulse, true, false);
}

void AMistLandExplorerCharacter::ApplyMovementSpeed()
{
    GetCharacterMovement()->MaxWalkSpeed = bIsSprinting ? SprintSpeed : JogSpeed;
}

void AMistLandExplorerCharacter::OnRep_Sprinting()
{
    ApplyMovementSpeed();
}

float AMistLandExplorerCharacter::GetHorizontalSpeedForAnimation() const
{
    return GetVelocity().Size2D();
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
}

void AMistLandExplorerCharacter::AdjustCameraZoom(float AxisValue)
{
    if (!IsLocallyControlled() || !CameraBoom || FMath::IsNearlyZero(AxisValue))
    {
        return;
    }

    CameraBoom->TargetArmLength = FMath::Clamp(
        CameraBoom->TargetArmLength - AxisValue * 48.0f,
        CameraZoomMin, CameraZoomMax);
}
