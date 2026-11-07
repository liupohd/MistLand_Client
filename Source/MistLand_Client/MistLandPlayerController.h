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
    UPROPERTY(Transient)
    TObjectPtr<UInputMappingContext> ExplorationContext;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> ForwardAction;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> RightAction;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> TurnAction;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> LookUpAction;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> JumpAction;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> SprintAction;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> DodgeAction;

    void BindExplorationInput();
    void HandleForward(const FInputActionValue& Value);
    void HandleRight(const FInputActionValue& Value);
    void HandleTurn(const FInputActionValue& Value);
    void HandleLookUp(const FInputActionValue& Value);
    void HandleJumpStart();
    void HandleJumpStop();
    void HandleSprintStart();
    void HandleSprintStop();
    void HandleDodge();
};
