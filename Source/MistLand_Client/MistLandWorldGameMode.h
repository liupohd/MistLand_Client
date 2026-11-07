#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MistLandWorldGameMode.generated.h"

/**
 * Dedicated-server world entry point. Does not execute for standalone/editor
 * clients and does not perform player authentication.
 */
UCLASS()
class MISTLAND_CLIENT_API AMistLandWorldGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    AMistLandWorldGameMode();
    virtual void StartPlay() override;

private:
    void ReportWorldStarted();
};
