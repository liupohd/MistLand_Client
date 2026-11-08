#include "MistLandGameInstance.h"

#include "Engine/World.h"
#include "UObject/UObjectGlobals.h"
#include "MoviePlayer.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SThrobber.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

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

    // The map load can block the game thread; UMG/actor ticking would freeze.
    // MoviePlayer drives a Slate-only widget during real map transitions.
    // It does not run in standard PIE or on headless Dedicated Servers.
    if (!IsRunningDedicatedServer() && IsMoviePlayerEnabled())
    {
        IGameMoviePlayer* MoviePlayer = GetMoviePlayer();
        if (MoviePlayer)
        {
            FLoadingScreenAttributes Loading;
            Loading.MinimumLoadingScreenDisplayTime = -1.0f;
            Loading.bAutoCompleteWhenLoadingCompletes = true;
            Loading.bWaitForManualStop = false;
            Loading.bMoviesAreSkippable = false;

            // No percentages or network progress are invented: this
            // indicates that Unreal is genuinely loading a level.
            Loading.WidgetLoadingScreen =
                SNew(SBorder)
                .BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
                .BorderBackgroundColor(FLinearColor(0.045f, 0.018f, 0.085f, 1.0f))
                .HAlign(HAlign_Center)
                .VAlign(VAlign_Center)
                [
                    SNew(SVerticalBox)
                    + SVerticalBox::Slot()
                    .AutoHeight()
                    .HAlign(HAlign_Center)
                    .Padding(0.0f, 0.0f, 0.0f, 22.0f)
                    [
                        SNew(STextBlock)
                        .Text(FText::FromString(TEXT("MISTLAND")))
                        .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 36))
                        .ColorAndOpacity(FSlateColor(FLinearColor(
                            0.88f, 0.68f, 0.32f, 1.0f)))
                    ]
                    + SVerticalBox::Slot()
                    .AutoHeight()
                    .HAlign(HAlign_Center)
                    .Padding(0.0f, 0.0f, 0.0f, 16.0f)
                    [
                        SNew(SThrobber)
                    ]
                    + SVerticalBox::Slot()
                    .AutoHeight()
                    .HAlign(HAlign_Center)
                    [
                        SNew(STextBlock)
                        .Text(FText::FromString(TEXT("CARREGANDO MUNDO")))
                        .ColorAndOpacity(FSlateColor(FLinearColor(
                            0.86f, 0.82f, 0.91f, 1.0f)))
                    ]
                ];

            MoviePlayer->SetupLoadingScreen(Loading);
        }
    }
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
