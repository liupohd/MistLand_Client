#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
class SWidget;
class UGameViewportClient;

#include "MistLandGameInstance.generated.h"

/** Startup lifecycle for the client and dedicated world, not authentication. */
UENUM(BlueprintType)
enum class EMistLandBootPhase : uint8
{
    Starting UMETA(DisplayName = "Starting"),
    LoadingMap UMETA(DisplayName = "Loading Map"),
    MapLoaded UMETA(DisplayName = "Map Loaded"),
    ShuttingDown UMETA(DisplayName = "Shutting Down")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
    FMistLandBootPhaseChanged,
    EMistLandBootPhase, PreviousPhase,
    EMistLandBootPhase, NewPhase);

/**
 * Persistent native entry point replacing the Unity GameRoot lifecycle.
 * The world GameMode and CharacterMovement keep their existing ownership.
 *
 * MapLoaded means the engine opened the world; it DOES NOT mean a player is
 * authenticated, has a selected character or is admitted to an instance.
 */
UCLASS()
class MISTLAND_CLIENT_API UMistLandGameInstance : public UGameInstance
{
    GENERATED_BODY()

public:
    virtual void Init() override;
    virtual void OnStart() override;
    virtual void Shutdown() override;

    UPROPERTY(BlueprintAssignable, Category = "MistLand|Boot")
    FMistLandBootPhaseChanged OnBootPhaseChanged;

    UFUNCTION(BlueprintPure, Category = "MistLand|Boot")
    EMistLandBootPhase GetBootPhase() const { return BootPhase; }

    UFUNCTION(BlueprintPure, Category = "MistLand|Boot")
    FString GetLoadedMapName() const { return LoadedMapName; }

    UFUNCTION(BlueprintPure, Category = "MistLand|Boot")
    FString GetPendingMapName() const { return PendingMapName; }

    UFUNCTION(BlueprintPure, Category = "MistLand|Boot")
    bool IsMapLoaded() const { return BootPhase == EMistLandBootPhase::MapLoaded; }

private:
    UPROPERTY(Transient)
    EMistLandBootPhase BootPhase = EMistLandBootPhase::Starting;

    UPROPERTY(Transient)
    FString LoadedMapName;

    UPROPERTY(Transient)
    FString PendingMapName;

    FDelegateHandle PreLoadMapDelegateHandle;
    FDelegateHandle PostLoadMapDelegateHandle;

    // Slate UI lives only in the local client and is cleaned up on travel.
    TSharedPtr<SWidget> FrontEndWidget;
    TWeakObjectPtr<UGameViewportClient> FrontEndViewport;

    void RefreshFrontEndForWorld(UWorld* World);
    void ShowFrontEnd();
    void HideFrontEnd();
#if !UE_BUILD_SHIPPING
    void EnterWorldForDevelopment();
#endif

    void SetBootPhase(EMistLandBootPhase NewPhase);
    void HandlePreLoadMap(const FString& InMapName);
    void HandlePostLoadMap(UWorld* LoadedWorld);
};
