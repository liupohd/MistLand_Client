#include "MistLandPlayerController.h"

#include "MistLandExplorerCharacter.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/Pawn.h"
#include "InputCoreTypes.h"
#include "Math/RotationMatrix.h"

AMistLandPlayerController::AMistLandPlayerController()
{
    bShowMouseCursor = false;
}

void AMistLandPlayerController::BeginPlay()
{
    Super::BeginPlay();
    if (IsLocalController())
    {
        SetInputMode(FInputModeGameOnly());
    }
}

void AMistLandPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();

    if (IsLocalController())
    {
        BindExplorationInput();
    }
}

void AMistLandPlayerController::BindExplorationInput()
{
    UEnhancedInputComponent* Enhanced = Cast<UEnhancedInputComponent>(InputComponent);
    ULocalPlayer* LocalPlayer = GetLocalPlayer();
    if (!Enhanced || !LocalPlayer)
    {
        UE_LOG(LogTemp, Error, TEXT("MistLand: Enhanced Input indisponivel no PlayerController."));
        return;
    }

    ExplorationContext = NewObject<UInputMappingContext>(this, FName(TEXT("MistLandExplorationMapping")));

    const auto MakeAction = [this](const TCHAR* Name, EInputActionValueType ValueType)
    {
        UInputAction* Action = NewObject<UInputAction>(this, FName(Name));
        Action->ValueType = ValueType;
        return Action;
    };

    ForwardAction = MakeAction(TEXT("MistLandMoveForward"), EInputActionValueType::Axis1D);
    RightAction = MakeAction(TEXT("MistLandMoveRight"), EInputActionValueType::Axis1D);
    TurnAction = MakeAction(TEXT("MistLandCameraYaw"), EInputActionValueType::Axis1D);
    LookUpAction = MakeAction(TEXT("MistLandCameraPitch"), EInputActionValueType::Axis1D);
    JumpAction = MakeAction(TEXT("MistLandJump"), EInputActionValueType::Boolean);
    SprintAction = MakeAction(TEXT("MistLandSprint"), EInputActionValueType::Boolean);
    DodgeAction = MakeAction(TEXT("MistLandDodge"), EInputActionValueType::Boolean);

    const auto MapPositive = [this](UInputAction* Action, const FKey& Key)
    {
        ExplorationContext->MapKey(Action, Key);
    };

    const auto MapNegative = [this](UInputAction* Action, const FKey& Key)
    {
        FEnhancedActionKeyMapping& Mapping = ExplorationContext->MapKey(Action, Key);
        Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(ExplorationContext));
    };

    // Desktop + controller + Unreal's native mobile virtual joystick axes.
    MapPositive(ForwardAction, EKeys::W);
    MapPositive(ForwardAction, EKeys::Up);
    MapNegative(ForwardAction, EKeys::S);
    MapNegative(ForwardAction, EKeys::Down);
    MapPositive(ForwardAction, EKeys::Gamepad_LeftY);

    MapPositive(RightAction, EKeys::D);
    MapPositive(RightAction, EKeys::Right);
    MapNegative(RightAction, EKeys::A);
    MapNegative(RightAction, EKeys::Left);
    MapPositive(RightAction, EKeys::Gamepad_LeftX);

    MapPositive(TurnAction, EKeys::MouseX);
    MapPositive(TurnAction, EKeys::Gamepad_RightX);
    MapNegative(LookUpAction, EKeys::MouseY);
    MapPositive(LookUpAction, EKeys::Gamepad_RightY);

    MapPositive(JumpAction, EKeys::SpaceBar);
    MapPositive(JumpAction, EKeys::Gamepad_FaceButton_Bottom);
    MapPositive(SprintAction, EKeys::LeftShift);
    MapPositive(SprintAction, EKeys::Gamepad_LeftThumbstick);
    MapPositive(DodgeAction, EKeys::LeftAlt);
    MapPositive(DodgeAction, EKeys::Gamepad_FaceButton_Right);

    Enhanced->BindAction(ForwardAction, ETriggerEvent::Triggered, this,
        &AMistLandPlayerController::HandleForward);
    Enhanced->BindAction(RightAction, ETriggerEvent::Triggered, this,
        &AMistLandPlayerController::HandleRight);
    Enhanced->BindAction(TurnAction, ETriggerEvent::Triggered, this,
        &AMistLandPlayerController::HandleTurn);
    Enhanced->BindAction(LookUpAction, ETriggerEvent::Triggered, this,
        &AMistLandPlayerController::HandleLookUp);
    Enhanced->BindAction(JumpAction, ETriggerEvent::Started, this,
        &AMistLandPlayerController::HandleJumpStart);
    Enhanced->BindAction(JumpAction, ETriggerEvent::Completed, this,
        &AMistLandPlayerController::HandleJumpStop);
    Enhanced->BindAction(JumpAction, ETriggerEvent::Canceled, this,
        &AMistLandPlayerController::HandleJumpStop);
    Enhanced->BindAction(SprintAction, ETriggerEvent::Started, this,
        &AMistLandPlayerController::HandleSprintStart);
    Enhanced->BindAction(SprintAction, ETriggerEvent::Completed, this,
        &AMistLandPlayerController::HandleSprintStop);
    Enhanced->BindAction(SprintAction, ETriggerEvent::Canceled, this,
        &AMistLandPlayerController::HandleSprintStop);
    Enhanced->BindAction(DodgeAction, ETriggerEvent::Started, this,
        &AMistLandPlayerController::HandleDodge);

    if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
            LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
    {
        Subsystem->AddMappingContext(ExplorationContext, 0);
    }
}

void AMistLandPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (ExplorationContext)
    {
        if (ULocalPlayer* LocalPlayer = GetLocalPlayer())
        {
            if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
                    LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
            {
                Subsystem->RemoveMappingContext(ExplorationContext);
            }
        }
    }

    Super::EndPlay(EndPlayReason);
}

void AMistLandPlayerController::HandleForward(const FInputActionValue& Value)
{
    if (APawn* ControlledPawn = GetPawn())
    {
        const FRotator YawOnly(0.0f, GetControlRotation().Yaw, 0.0f);
        ControlledPawn->AddMovementInput(
            FRotationMatrix(YawOnly).GetUnitAxis(EAxis::X), Value.Get<float>());
    }
}

void AMistLandPlayerController::HandleRight(const FInputActionValue& Value)
{
    if (APawn* ControlledPawn = GetPawn())
    {
        const FRotator YawOnly(0.0f, GetControlRotation().Yaw, 0.0f);
        ControlledPawn->AddMovementInput(
            FRotationMatrix(YawOnly).GetUnitAxis(EAxis::Y), Value.Get<float>());
    }
}

void AMistLandPlayerController::HandleTurn(const FInputActionValue& Value)
{
    AddYawInput(Value.Get<float>() * 0.9f);
}

void AMistLandPlayerController::HandleLookUp(const FInputActionValue& Value)
{
    AddPitchInput(Value.Get<float>() * 0.75f);
}

void AMistLandPlayerController::HandleJumpStart()
{
    if (ACharacter* ControlledCharacter = GetCharacter())
    {
        ControlledCharacter->Jump();
    }
}

void AMistLandPlayerController::HandleJumpStop()
{
    if (ACharacter* ControlledCharacter = GetCharacter())
    {
        ControlledCharacter->StopJumping();
    }
}

void AMistLandPlayerController::HandleSprintStart()
{
    if (AMistLandExplorerCharacter* ControlledCharacter =
            Cast<AMistLandExplorerCharacter>(GetCharacter()))
    {
        ControlledCharacter->SetSprintRequested(true);
    }
}

void AMistLandPlayerController::HandleSprintStop()
{
    if (AMistLandExplorerCharacter* ControlledCharacter =
            Cast<AMistLandExplorerCharacter>(GetCharacter()))
    {
        ControlledCharacter->SetSprintRequested(false);
    }
}

void AMistLandPlayerController::HandleDodge()
{
    if (AMistLandExplorerCharacter* ControlledCharacter =
            Cast<AMistLandExplorerCharacter>(GetCharacter()))
    {
        ControlledCharacter->RequestDodge();
    }
}
