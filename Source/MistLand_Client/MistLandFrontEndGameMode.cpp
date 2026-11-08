#include "MistLandFrontEndGameMode.h"

#include "GameFramework/PlayerController.h"

AMistLandFrontEndGameMode::AMistLandFrontEndGameMode()
{
    // The entry screen has no world character; the world map retains its
    // existing MistLandWorldGameMode, Pawn and PlayerController.
    DefaultPawnClass = nullptr;
    bStartPlayersAsSpectators = true;
    PlayerControllerClass = APlayerController::StaticClass();
}

void AMistLandFrontEndGameMode::PostLogin(APlayerController* NewPlayer)
{
    Super::PostLogin(NewPlayer);

    if (NewPlayer && NewPlayer->IsLocalController())
    {
        NewPlayer->bShowMouseCursor = true;
        NewPlayer->SetInputMode(FInputModeUIOnly());
    }
}
