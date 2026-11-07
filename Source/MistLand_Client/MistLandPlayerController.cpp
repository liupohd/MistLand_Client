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
    MouseYawAction = MakeAction(TEXT("MistLandMouseYaw"), EInputActionValueType::Axis1D);
    MousePitchAction = MakeAction(TEXT("MistLandMousePitch"), EInputActionValueType::Axis1D);
    StickYawAction = MakeAction(TEXT("MistLandStickYaw"), EInputActionValueType::Axis1D);
    StickPitchAction = MakeAction(TEXT("MistLandStickPitch"), EInputActionValueType::Axis1D);
    ZoomAction = MakeAction(TEXT("MistLandCameraZoom"), EInputActionValueType::Axis1D);
    JumpAction = MakeAction(TEXT("MistLandJump"), EInputActionValueType::Boolean);
    SprintAction = MakeAction(TEXT("MistLandSprint"), EInputActionValueType::Boolean);
    DodgeAction = MakeAction(TEXT("MistLandDodge"), EInputActionValueType::Boolean);
    CrouchAction = MakeAction(TEXT("MistLandCrouch"), EInputActionValueType::Boolean);
    CombatTargetAction = MakeAction(TEXT("MistLandCombatTarget"), EInputActionValueType::Boolean);
    CombatCycleLeftAction = MakeAction(TEXT("MistLandCombatCycleLeft"), EInputActionValueType::Boolean);
    CombatCycleRightAction = MakeAction(TEXT("MistLandCombatCycleRight"), EInputActionValueType::Boolean);
    CombatSlotActions.Reset();
    for (int32 SlotIndex = 0; SlotIndex < 6; ++SlotIndex)
    {
        const FString Name = FString::Printf(TEXT("MistLandCombatSlot%d"), SlotIndex);
        CombatSlotActions.Add(MakeAction(*Name, EInputActionValueType::Boolean));
    }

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

    // Mouse reports delta per frame; stick reports a continuous axis.
    // Handle them separately so stick speed is frame-rate independent.
    MapPositive(MouseYawAction, EKeys::MouseX);
    MapPositive(MousePitchAction, EKeys::MouseY);
    MapPositive(StickYawAction, EKeys::Gamepad_RightX);
    MapPositive(StickPitchAction, EKeys::Gamepad_RightY);
    MapPositive(ZoomAction, EKeys::MouseWheelAxis);

    MapPositive(JumpAction, EKeys::SpaceBar);
    MapPositive(JumpAction, EKeys::Gamepad_FaceButton_Bottom);
    MapPositive(SprintAction, EKeys::LeftShift);
    MapPositive(SprintAction, EKeys::Gamepad_LeftThumbstick);
    MapPositive(DodgeAction, EKeys::LeftAlt);
    MapPositive(DodgeAction, EKeys::Gamepad_FaceButton_Right);

    // Toggle crouch. Same action can be called by future mobile HUD controls.
    MapPositive(CrouchAction, EKeys::LeftControl);
    MapPositive(CrouchAction, EKeys::C);
    MapPositive(CrouchAction, EKeys::Gamepad_RightThumbstick);

    // Combat camera + input only. A source-verified SkillBase executor is
    // required before these presses can deal damage or spend resources.
    MapPositive(CombatTargetAction, EKeys::Tab);
    MapPositive(CombatTargetAction, EKeys::Gamepad_LeftShoulder);
    MapPositive(CombatCycleLeftAction, EKeys::Q);
    MapPositive(CombatCycleLeftAction, EKeys::Gamepad_DPad_Left);
    MapPositive(CombatCycleRightAction, EKeys::E);
    MapPositive(CombatCycleRightAction, EKeys::Gamepad_DPad_Right);
    MapPositive(CombatSlotActions[0], EKeys::LeftMouseButton);
    MapPositive(CombatSlotActions[0], EKeys::Gamepad_RightShoulder);
    MapPositive(CombatSlotActions[1], EKeys::One);
    MapPositive(CombatSlotActions[2], EKeys::Two);
    MapPositive(CombatSlotActions[3], EKeys::Three);
    MapPositive(CombatSlotActions[4], EKeys::Four);
    MapPositive(CombatSlotActions[5], EKeys::R);
    MapPositive(CombatSlotActions[5], EKeys::Gamepad_FaceButton_Top);

    Enhanced->BindAction(ForwardAction, ETriggerEvent::Triggered, this,
        &AMistLandPlayerController::HandleForward);
    Enhanced->BindAction(ForwardAction, ETriggerEvent::Completed, this,
        &AMistLandPlayerController::HandleForwardReleased);
    Enhanced->BindAction(ForwardAction, ETriggerEvent::Canceled, this,
        &AMistLandPlayerController::HandleForwardReleased);
    Enhanced->BindAction(RightAction, ETriggerEvent::Triggered, this,
        &AMistLandPlayerController::HandleRight);
    Enhanced->BindAction(RightAction, ETriggerEvent::Completed, this,
        &AMistLandPlayerController::HandleRightReleased);
    Enhanced->BindAction(RightAction, ETriggerEvent::Canceled, this,
        &AMistLandPlayerController::HandleRightReleased);
    Enhanced->BindAction(MouseYawAction, ETriggerEvent::Triggered, this,
        &AMistLandPlayerController::HandleMouseYaw);
    Enhanced->BindAction(MousePitchAction, ETriggerEvent::Triggered, this,
        &AMistLandPlayerController::HandleMousePitch);
    Enhanced->BindAction(StickYawAction, ETriggerEvent::Triggered, this,
        &AMistLandPlayerController::HandleStickYaw);
    Enhanced->BindAction(StickPitchAction, ETriggerEvent::Triggered, this,
        &AMistLandPlayerController::HandleStickPitch);
    Enhanced->BindAction(ZoomAction, ETriggerEvent::Triggered, this,
        &AMistLandPlayerController::HandleZoom);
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
    Enhanced->BindAction(CrouchAction, ETriggerEvent::Started, this,
        &AMistLandPlayerController::HandleCrouch);
    Enhanced->BindAction(CombatTargetAction, ETriggerEvent::Started, this,
        &AMistLandPlayerController::HandleCombatTarget);
    Enhanced->BindAction(CombatCycleLeftAction, ETriggerEvent::Started, this,
        &AMistLandPlayerController::HandleCombatCycleLeft);
    Enhanced->BindAction(CombatCycleRightAction, ETriggerEvent::Started, this,
        &AMistLandPlayerController::HandleCombatCycleRight);
    Enhanced->BindAction(CombatSlotActions[0], ETriggerEvent::Started, this,
        &AMistLandPlayerController::HandleBasicAttack);
    Enhanced->BindAction(CombatSlotActions[1], ETriggerEvent::Started, this,
        &AMistLandPlayerController::HandleCombatSkill1);
    Enhanced->BindAction(CombatSlotActions[2], ETriggerEvent::Started, this,
        &AMistLandPlayerController::HandleCombatSkill2);
    Enhanced->BindAction(CombatSlotActions[3], ETriggerEvent::Started, this,
        &AMistLandPlayerController::HandleCombatSkill3);
    Enhanced->BindAction(CombatSlotActions[4], ETriggerEvent::Started, this,
        &AMistLandPlayerController::HandleCombatSkill4);
    Enhanced->BindAction(CombatSlotActions[5], ETriggerEvent::Started, this,
        &AMistLandPlayerController::HandleCombatUltimate);

    if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
            LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
    {
        Subsystem->AddMappingContext(ExplorationContext, 0);
    }
}

void AMistLandPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    MoveForwardAxis = 0.0f;
    MoveRightAxis = 0.0f;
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
    MoveForwardAxis = Value.Get<float>();
    if (APawn* ControlledPawn = GetPawn())
    {
        const FRotator YawOnly(0.0f, GetControlRotation().Yaw, 0.0f);
        ControlledPawn->AddMovementInput(
            FRotationMatrix(YawOnly).GetUnitAxis(EAxis::X), MoveForwardAxis);
    }
}

void AMistLandPlayerController::HandleRight(const FInputActionValue& Value)
{
    MoveRightAxis = Value.Get<float>();
    if (APawn* ControlledPawn = GetPawn())
    {
        const FRotator YawOnly(0.0f, GetControlRotation().Yaw, 0.0f);
        ControlledPawn->AddMovementInput(
            FRotationMatrix(YawOnly).GetUnitAxis(EAxis::Y), MoveRightAxis);
    }
}

void AMistLandPlayerController::HandleForwardReleased()
{
    MoveForwardAxis = 0.0f;
}

void AMistLandPlayerController::HandleRightReleased()
{
    MoveRightAxis = 0.0f;
}

void AMistLandPlayerController::ApplyCameraDelta(float YawDelta, float PitchDelta)
{
    if (!IsLocalController())
    {
        return;
    }

    FRotator UpdatedRotation = GetControlRotation();
    UpdatedRotation.Yaw = FRotator::NormalizeAxis(UpdatedRotation.Yaw + YawDelta);
    UpdatedRotation.Pitch = FMath::Clamp(
        FRotator::NormalizeAxis(UpdatedRotation.Pitch) + PitchDelta,
        -68.0f, 52.0f);
    UpdatedRotation.Roll = 0.0f;
    SetControlRotation(UpdatedRotation);
}

void AMistLandPlayerController::HandleMouseYaw(const FInputActionValue& Value)
{
    ApplyCameraDelta(Value.Get<float>() * MouseDegreesPerPixel, 0.0f);
}

void AMistLandPlayerController::HandleMousePitch(const FInputActionValue& Value)
{
    ApplyCameraDelta(0.0f, Value.Get<float>() * MouseDegreesPerPixel);
}

void AMistLandPlayerController::HandleStickYaw(const FInputActionValue& Value)
{
    if (const UWorld* World = GetWorld())
    {
        ApplyCameraDelta(Value.Get<float>() * StickDegreesPerSecond
            * World->GetDeltaSeconds(), 0.0f);
    }
}

void AMistLandPlayerController::HandleStickPitch(const FInputActionValue& Value)
{
    if (const UWorld* World = GetWorld())
    {
        ApplyCameraDelta(0.0f, Value.Get<float>() * StickDegreesPerSecond
            * World->GetDeltaSeconds());
    }
}

void AMistLandPlayerController::HandleZoom(const FInputActionValue& Value)
{
    if (AMistLandExplorerCharacter* ControlledCharacter =
            Cast<AMistLandExplorerCharacter>(GetCharacter()))
    {
        const float WheelDelta = Value.Get<float>();
        if (FMath::IsNearlyZero(WheelDelta))
        {
            return;
        }

        // Wheel always controls zoom, including with a target locked.
        // Q/E and gamepad D-pad remain the dedicated target-cycle keys.
        ControlledCharacter->AdjustCameraZoom(WheelDelta);
    }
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
        const FRotator YawOnly(0.0f, GetControlRotation().Yaw, 0.0f);
        const FRotationMatrix CameraBasis(YawOnly);

        // Combine both live input axes, including WASD diagonals and analog.
        // The Pawn's last consumed input may be only one prior component.
        const FVector2D MoveAxes(MoveForwardAxis, MoveRightAxis);
        FVector DodgeDirection;
        if (MoveAxes.SizeSquared() > FMath::Square(0.12f))
        {
            DodgeDirection =
                CameraBasis.GetUnitAxis(EAxis::X) * MoveAxes.X +
                CameraBasis.GetUnitAxis(EAxis::Y) * MoveAxes.Y;
            DodgeDirection = DodgeDirection.GetSafeNormal2D();
        }
        else
        {
            // With no held movement, always go toward the camera's yaw.
            DodgeDirection = CameraBasis.GetUnitAxis(EAxis::X);
        }

        ControlledCharacter->RequestDodge(DodgeDirection);
    }
}

void AMistLandPlayerController::HandleCrouch()
{
    if (AMistLandExplorerCharacter* ControlledCharacter =
            Cast<AMistLandExplorerCharacter>(GetCharacter()))
    {
        ControlledCharacter->ToggleCrouch();
    }
}

void AMistLandPlayerController::HandleCombatTarget()
{
    if (AMistLandExplorerCharacter* ControlledCharacter =
            Cast<AMistLandExplorerCharacter>(GetCharacter()))
    {
        ControlledCharacter->ToggleCombatTargetLock();
    }
}

void AMistLandPlayerController::HandleCombatCycleLeft()
{
    if (AMistLandExplorerCharacter* ControlledCharacter =
            Cast<AMistLandExplorerCharacter>(GetCharacter()))
    {
        ControlledCharacter->CycleCombatTarget(-1);
    }
}

void AMistLandPlayerController::HandleCombatCycleRight()
{
    if (AMistLandExplorerCharacter* ControlledCharacter =
            Cast<AMistLandExplorerCharacter>(GetCharacter()))
    {
        ControlledCharacter->CycleCombatTarget(1);
    }
}

void AMistLandPlayerController::ForwardCombatSlot(int32 SlotIndex)
{
    if (AMistLandExplorerCharacter* ControlledCharacter =
            Cast<AMistLandExplorerCharacter>(GetCharacter()))
    {
        ControlledCharacter->PreviewCombatSlotInput(SlotIndex);
    }
}

void AMistLandPlayerController::HandleBasicAttack() { ForwardCombatSlot(0); }
void AMistLandPlayerController::HandleCombatSkill1() { ForwardCombatSlot(1); }
void AMistLandPlayerController::HandleCombatSkill2() { ForwardCombatSlot(2); }
void AMistLandPlayerController::HandleCombatSkill3() { ForwardCombatSlot(3); }
void AMistLandPlayerController::HandleCombatSkill4() { ForwardCombatSlot(4); }
void AMistLandPlayerController::HandleCombatUltimate() { ForwardCombatSlot(5); }
