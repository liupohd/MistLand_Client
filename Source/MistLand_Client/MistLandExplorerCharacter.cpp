#include "MistLandExplorerCharacter.h"
#include "MistLandInventoryComponent.h"
#include "MistLandInventoryToggle.h"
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
    PreviewCharacterMesh = TSoftObjectPtr<USkeletalMesh>(
        FSoftObjectPath(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple")));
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
    CreateDefaultSubobject<UMistLandInventoryToggle>(TEXT("InventoryToggle"));
}
