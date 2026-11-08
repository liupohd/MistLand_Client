#include "MistLandGameInstance.h"

#include "Engine/World.h"
#include "UObject/CoreUObjectDelegates.h"

void UMistLandGameInstance::Init()
{
    Super::Init();

    // Attach to the real engine map lifecycle rather than a synthetic timer.
    // The handles are released in Shutdown, including on PIE stop/restart.
    PreLoadMapDelegateHandle = FCoreUObjectDelegates::PreLoadMap.AddUObject(
        this, &UMistLandGameInstance::HandlePreLoadMap);
    PostLoadMapDelegateHandle =
        FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(
            this, &UMistLandGameInstance::HandlePostLoadMap);

    UE_LOG(LogTemp, Display, TEXT("MistLand Boot: GameInstance initialized."));
}

void UMistLandGameInstance::OnStart()
{
    Super::OnStart();

    // Initial startup maps can finish loading before OnStart or before our
    // post-load delegate is observed; cover both without double broadcasting.
    if (UWorld* World = GetWorld())
    {
        HandlePostLoadMap(World);
    }
}

void UMistLandGameInstance::Shutdown()
{
    SetBootPhase(EMistLandBootPhase::ShuttingDown);

    if (PreLoadMapDelegateHandle.IsValid())
    {
        FCoreUObjectDelegates::PreLoadMap.Remove(PreLoadMapDelegateHandle);
        PreLoadMapDelegateHandle.Reset();
    }

    if (PostLoadMapDelegateHandle.IsValid())
    {
        FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(
            PostLoadMapDelegateHandle);
        PostLoadMapDelegateHandle.Reset();
    }

    PendingMapName.Empty();
    LoadedMapName.Empty();
    Super::Shutdown();
}

void UMistLandGameInstance::SetBootPhase(EMistLandBootPhase NewPhase)
{
    if (BootPhase == NewPhase)
    {
        return;
    }

    const EMistLandBootPhase Previous = BootPhase;
    BootPhase = NewPhase;
    OnBootPhaseChanged.Broadcast(Previous, NewPhase);
}

void UMistLandGameInstance::HandlePreLoadMap(const FString& InMapName)
{
    if (BootPhase == EMistLandBootPhase::ShuttingDown)
    {
        return;
    }

    PendingMapName = InMapName;
    LoadedMapName.Empty();
    SetBootPhase(EMistLandBootPhase::LoadingMap);
    UE_LOG(LogTemp, Display, TEXT("MistLand Boot: loading map %s"),
        *PendingMapName);
}

void UMistLandGameInstance::HandlePostLoadMap(UWorld* LoadedWorld)
{
    if (!IsValid(LoadedWorld) ||
        !LoadedWorld->IsGameWorld() ||
        LoadedWorld->GetGameInstance() != this ||
        BootPhase == EMistLandBootPhase::ShuttingDown)
    {
        // In multi-PIE every instance receives global map delegates.
        // Only the GameInstance that owns this world may mark it loaded.
        return;
    }

    const FString NewMapName = LoadedWorld->GetOutermost()->GetName();
    if (NewMapName == LoadedMapName &&
        BootPhase == EMistLandBootPhase::MapLoaded)
    {
        return;
    }

    LoadedMapName = NewMapName;
    PendingMapName.Empty();
    SetBootPhase(EMistLandBootPhase::MapLoaded);
    UE_LOG(LogTemp, Display, TEXT("MistLand Boot: map loaded: %s"),
        *LoadedMapName);
}
