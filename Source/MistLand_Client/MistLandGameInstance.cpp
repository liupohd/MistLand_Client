#include "MistLandGameInstance.h"

#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/UObjectGlobals.h"
#include "MoviePlayer.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SThrobber.h"
#include "Widgets/Input/SButton.h"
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
        // OnStart can run after the map delegate but before the viewport is
        // attached. Recheck so the very first boot shows its menu.
        RefreshFrontEndForWorld(World);
    }
}

void UMistLandGameInstance::Shutdown()
{
    HideFrontEnd();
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
        RefreshFrontEndForWorld(LoadedWorld);
        return;
    }

    LoadedMapName = NewMapName;
    PendingMapName.Empty();
    SetBootPhase(EMistLandBootPhase::MapLoaded);
    UE_LOG(LogTemp, Display, TEXT("MistLand Boot: map loaded: %s"),
        *LoadedMapName);

    RefreshFrontEndForWorld(LoadedWorld);
}

void UMistLandGameInstance::RefreshFrontEndForWorld(UWorld* World)
{
    if (!IsValid(World) ||
        !World->IsGameWorld() ||
        World->GetGameInstance() != this ||
        IsRunningDedicatedServer())
    {
        return;
    }

    // The built-in Entry level has no Manny/world geometry. Only that map
    // owns the frontend. Other maps retain their normal gameplay/input.
    if (UGameplayStatics::GetCurrentLevelName(World, true) == TEXT("Entry"))
    {
        ShowFrontEnd();
    }
    else
    {
        HideFrontEnd();
    }
}

void UMistLandGameInstance::ShowFrontEnd()
{
    if (IsRunningDedicatedServer() || FrontEndWidget.IsValid())
    {
        return;
    }

    UGameViewportClient* Viewport = GetGameViewportClient();
    if (!Viewport || Viewport->GetGameInstance() != this)
    {
        return;
    }

    TSharedRef<SVerticalBox> Panel = SNew(SVerticalBox);

    Panel->AddSlot()
    .AutoHeight()
    .HAlign(HAlign_Center)
    .Padding(0.0f, 0.0f, 0.0f, 18.0f)
    [
        SNew(STextBlock)
        .Text(FText::FromString(TEXT("MISTLAND")))
        .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 56))
        .ColorAndOpacity(FSlateColor(FLinearColor(0.9f, 0.71f, 0.36f, 1.0f)))
    ];

    Panel->AddSlot()
    .AutoHeight()
    .HAlign(HAlign_Center)
    .Padding(0.0f, 0.0f, 0.0f, 28.0f)
    [
        SNew(STextBlock)
        .Text(FText::FromString(TEXT("O MUNDO AGUARDA")))
        .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 17))
        .ColorAndOpacity(FSlateColor(FLinearColor(0.84f, 0.80f, 0.90f, 1.0f)))
    ];

    Panel->AddSlot()
    .AutoHeight()
    .HAlign(HAlign_Center)
    .Padding(0.0f, 0.0f, 0.0f, 14.0f)
    [
        SNew(STextBlock)
        .Text(FText::FromString(TEXT("LOGIN: aguardando integracao com o LoginServer")))
        .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 13))
        .ColorAndOpacity(FSlateColor(FLinearColor(0.77f, 0.72f, 0.81f, 1.0f)))
    ];

#if !UE_BUILD_SHIPPING
    Panel->AddSlot()
    .AutoHeight()
    .HAlign(HAlign_Center)
    .Padding(0.0f, 12.0f, 0.0f, 0.0f)
    [
        SNew(SButton)
        .Text(FText::FromString(TEXT("ENTRAR NO MUNDO (DESENVOLVIMENTO)")))
        .ContentPadding(FMargin(26.0f, 13.0f))
        .ButtonColorAndOpacity(FLinearColor(0.58f, 0.36f, 0.72f, 1.0f))
        .OnClicked_Lambda([WeakSelf = TWeakObjectPtr<UMistLandGameInstance>(this)]()
        {
            if (UMistLandGameInstance* Instance = WeakSelf.Get())
            {
                Instance->EnterWorldForDevelopment();
            }
            return FReply::Handled();
        })
    ];
#else
    Panel->AddSlot()
    .AutoHeight()
    .HAlign(HAlign_Center)
    .Padding(0.0f, 12.0f, 0.0f, 0.0f)
    [
        SNew(STextBlock)
        .Text(FText::FromString(TEXT("Acesso indisponivel ate conectar autenticacao real")))
        .ColorAndOpacity(FSlateColor(FLinearColor(0.9f, 0.71f, 0.36f, 1.0f)))
    ];
#endif

    TSharedRef<SWidget> Screen =
        SNew(SBorder)
        .BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
        .BorderBackgroundColor(FLinearColor(0.042f, 0.018f, 0.075f, 1.0f))
        .HAlign(HAlign_Center)
        .VAlign(VAlign_Center)
        [
            Panel
        ];

    FrontEndWidget = Screen;
    FrontEndViewport = Viewport;
    Viewport->AddViewportWidgetContent(Screen, 200);
    UE_LOG(LogTemp, Display, TEXT("MistLand Boot: frontend ativo no mapa Entry."));
}

void UMistLandGameInstance::HideFrontEnd()
{
    if (!FrontEndWidget.IsValid())
    {
        return;
    }

    if (UGameViewportClient* Viewport = FrontEndViewport.Get())
    {
        Viewport->RemoveViewportWidgetContent(FrontEndWidget.ToSharedRef());
    }

    FrontEndWidget.Reset();
    FrontEndViewport.Reset();
}

#if !UE_BUILD_SHIPPING
void UMistLandGameInstance::EnterWorldForDevelopment()
{
    UWorld* World = GetWorld();
    if (!World ||
        World->GetNetMode() != NM_Standalone ||
        UGameplayStatics::GetCurrentLevelName(World, true) != TEXT("Entry"))
    {
        UE_LOG(LogTemp, Warning,
            TEXT("MistLand Boot: entrada de desenvolvimento apenas no Entry local standalone."));
        return;
    }

    // Explicit local developer-only travel. Not account authentication.
    HideFrontEnd();
    UE_LOG(LogTemp, Display, TEXT("MistLand Boot: abrindo mundo local em modo desenvolvimento."));
    UGameplayStatics::OpenLevel(World, FName(TEXT("MistLand_World")), true);
}
#endif
