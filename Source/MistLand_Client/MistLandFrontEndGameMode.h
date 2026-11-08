#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MistLandFrontEndGameMode.generated.h"

/** No gameplay pawn, replication setup or world heartbeat in the Entry map. */
UCLASS()
class MISTLAND_CLIENT_API AMistLandFrontEndGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    AMistLandFrontEndGameMode();
    virtual void PostLogin(APlayerController* NewPlayer) override;
};
