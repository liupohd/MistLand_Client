#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "TimerManager.h"
#include "MistLandWorldGameMode.generated.h"

/**
 * Dedicated Unreal world authority for gameplay and instance lifecycle.
 * No player authentication or persistent account data is implemented here.
 */
UCLASS()
class MISTLAND_CLIENT_API AMistLandWorldGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    AMistLandWorldGameMode();
    virtual void StartPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    /** Ensures a player pawn exists even if the map has no PlayerStart. */
    virtual void RestartPlayer(AController* NewPlayer) override;

private:
    FString InstanceId;
    FString InstanceToken;
    int32 InstancePort = 0;
    bool bWorldRegistered = false;
    FTimerHandle InstanceHeartbeatTimer;

    bool ReadInstanceLaunchParameters();
    bool SendInstanceManagerCommand(const FString& Command,
                                    const FString& ExpectedReply) const;
    void MaintainWorldRegistration();

    /** Spawn location used when the map has no PlayerStart. */
    FVector GetFallbackSpawnLocation() const;
};
