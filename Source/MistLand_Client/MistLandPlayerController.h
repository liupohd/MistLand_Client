#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "MistLandPlayerController.generated.h"

class UInputMappingContext;
class UInputAction;
struct FInputActionValue;

/**
 * Native exploration input for keyboard/mouse, controller and mobile stick.
 * Uses Enhanced Input actions created by the project code: no new .uasset needed.
 * Mobile action buttons/UI will be connected to these same character actions.
 */
UCLASS(Blueprintable)
class MISTLAND_CLIENT_API AMistLandPlayerController : public APlayerController
{
    GENERATED_BODY()

public:
    AMistLandPlayerController();

protected:
    virtual void BeginPlay() override;
    virtual void SetupInputComponent() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    /** Degrees per mouse pixel; independent from frame rate. */
    UPROPERTY(EditDefaultsOnly, Category="MistLand|Input", meta=(ClampMin="0.01", ClampMax="2.0"))
    float MouseDegreesPerPixel = 0.20f;

    /** Maximum analog look rate in degrees/second. */
    UPROPERTY(EditDefaultsOnly, Category="MistLand|Input", meta=(ClampMin="10", ClampMax="360"))
    float StickDegreesPerSecond = 130.0f;

    UPROPERTY(Transient)
    TObjectPtr<UInputMappingContext> ExplorationContext;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> ForwardAction;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> RightAction;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> MouseYawAction;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> MousePitchAction;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> StickYawAction;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> StickPitchAction;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> ZoomAction;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> JumpAction;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> SprintAction;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> DodgeAction;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> CrouchAction;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> CombatTargetAction;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> CombatCycleLeftAction;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> CombatCycleRightAction;

    /** 0=basic attack, 1..4=skills, 5=ultimate; UI-only until L03. */
    UPROPERTY(Transient)
    TArray<TObjectPtr<UInputAction>> CombatSlotActions;

    // Last live Enhanced Input axes (never stale consumed Pawn movement).
    float MoveForwardAxis = 0.0f;
    float MoveRightAxis = 0.0f;

    void BindExplorationInput();
    void HandleForward(const FInputActionValue& Value);
    void HandleRight(const FInputActionValue& Value);
    void HandleForwardReleased();
    void HandleRightReleased();
    void HandleMouseYaw(const FInputActionValue& Value);
    void HandleMousePitch(const FInputActionValue& Value);
    void HandleStickYaw(const FInputActionValue& Value);
    void HandleStickPitch(const FInputActionValue& Value);
    void HandleZoom(const FInputActionValue& Value);
    void ApplyCameraDelta(float YawDelta, float PitchDelta);
    void HandleJumpStart();
    void HandleJumpStop();
    void HandleSprintStart();
    void HandleSprintStop();
    void HandleDodge();
    void HandleCrouch();
    void HandleCombatTarget();
    void HandleCombatCycleLeft();
    void HandleCombatCycleRight();
    void HandleBasicAttack();
    void HandleCombatSkill1();
    void HandleCombatSkill2();
    void HandleCombatSkill3();
    void HandleCombatSkill4();
    void HandleCombatUltimate();
    void ForwardCombatSlot(int32 SlotIndex);
};
