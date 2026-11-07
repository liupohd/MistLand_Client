#include "MistLandExplorerCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Net/UnrealNetwork.h"

AMistLandExplorerCharacter::AMistLandExplorerCharacter()
{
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
    Movement->RotationRate = FRotator(0.0f, 560.0f, 0.0f);
    Movement->MaxWalkSpeed = JogSpeed;
    Movement->JumpZVelocity = 560.0f;
    Movement->AirControl = 0.34f;
    Movement->MaxAcceleration = 1800.0f;
    Movement->BrakingDecelerationWalking = 1700.0f;

    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(RootComponent);
    CameraBoom->TargetArmLength = 350.0f;
    CameraBoom->SocketOffset = FVector(0.0f, 0.0f, 65.0f);
    CameraBoom->bUsePawnControlRotation = true;
    CameraBoom->bEnableCameraLag = true;
    CameraBoom->CameraLagSpeed = 11.0f;

    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
    FollowCamera->bUsePawnControlRotation = false;
}

void AMistLandExplorerCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (!HasAuthority() || DeltaSeconds <= 0.0f)
    {
        return;
    }

    const float Now = GetWorld()->GetTimeSeconds();
    const UCharacterMovementComponent* Movement = GetCharacterMovement();
    const bool bMoving = GetVelocity().SizeSquared2D() > FMath::Square(20.0f);
    const bool bMaySprint = bSprintRequested && Movement->IsMovingOnGround()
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

void AMistLandExplorerCharacter::SetSprintRequested(bool bRequested)
{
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

void AMistLandExplorerCharacter::RequestDodge()
{
    if (HasAuthority())
    {
        PerformDodgeOnServer();
    }
    else if (IsLocallyControlled())
    {
        ServerRequestDodge();
    }
}

void AMistLandExplorerCharacter::ServerRequestDodge_Implementation()
{
    PerformDodgeOnServer();
}

void AMistLandExplorerCharacter::PerformDodgeOnServer()
{
    if (!HasAuthority() || !GetCharacterMovement()->IsMovingOnGround()
        || CurrentStamina < DodgeStaminaCost)
    {
        return;
    }

    const float Now = GetWorld()->GetTimeSeconds();
    if (Now - LastDodgeTime < DodgeCooldown)
    {
        return;
    }

    FVector Direction = GetVelocity().GetSafeNormal2D();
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
