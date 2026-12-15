#include "MistLandGameInstance.h"
#include "MistLandRememberMe.h"
#include "SMistLandCharacterFrontEnd.h"
#include "MistLandAppearanceComponent.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"

#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/ConfigCacheIni.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "UObject/UObjectGlobals.h"
#include "MoviePlayer.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SThrobber.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
bool ParseClientVersion(const FString& Version, TArray<int32>& Segments)
{
    TArray<FString> Parts;
    Version.ParseIntoArray(Parts, TEXT("."), false);
    if (Parts.Num() < 2 || Parts.Num() > 4)
    {
        return false;
    }

    for (const FString& Part : Parts)
    {
        if (Part.IsEmpty() || Part.Len() > 6)
        {
            return false;
        }

        for (const TCHAR Ch : Part)
        {
            if (Ch < TEXT('0') || Ch > TEXT('9'))
            {
                return false;
            }
        }

        Segments.Add(FCString::Atoi(*Part));
    }
    return true;
}

int32 CompareClientVersions(const TArray<int32>& Left, const TArray<int32>& Right)
{
    for (int32 Index = 0; Index < 4; ++Index)
    {
        const int32 A = Left.IsValidIndex(Index) ? Left[Index] : 0;
        const int32 B = Right.IsValidIndex(Index) ? Right[Index] : 0;
        if (A < B) return -1;
        if (A > B) return 1;
    }
    return 0;
}

void ReadInstalledUpdateVersions(FString& ClientVersion, FString& ContentVersion)
{
    if (GConfig)
    {
        GConfig->GetString(
            TEXT("/Script/EngineSettings.GeneralProjectSettings"),
            TEXT("ProjectVersion"), ClientVersion, GGameIni);
        GConfig->GetString(TEXT("MistLandUpdates"),
            TEXT("BundledContentVersion"), ContentVersion, GGameIni);
    }

#if !UE_BUILD_SHIPPING
    // Built-in values only for the development build when the editor has
    // not reloaded DefaultGame.ini. Never treat them as signed patch data.
    if (ClientVersion.IsEmpty())
    {
        ClientVersion = TEXT("0.1.0");
        UE_LOG(LogTemp, Warning,
            TEXT("MistLand Update: ProjectVersion ausente na configuracao carregada; usando 0.1.0 em desenvolvimento."));
    }
    if (ContentVersion.IsEmpty())
    {
        ContentVersion = TEXT("0");
        UE_LOG(LogTemp, Warning,
            TEXT("MistLand Update: BundledContentVersion ausente na configuracao carregada; usando 0 em desenvolvimento."));
    }
#endif
}

FString GetMistLandPlatform()
{
#if PLATFORM_WINDOWS
    return TEXT("windows");
#elif PLATFORM_ANDROID
    return TEXT("android");
#elif PLATFORM_IOS
    return TEXT("ios");
#else
    return FString();
#endif
}

bool AllowedUpdateEndpoint(const FString& Url)
{
    if (Url.StartsWith(TEXT("https://"), ESearchCase::IgnoreCase))
    {
        return true;
    }

#if !UE_BUILD_SHIPPING
    // XAMPP local development only; no remote plaintext HTTP endpoints.
    return Url.StartsWith(TEXT("http://127.0.0.1/"), ESearchCase::IgnoreCase) ||
        Url.StartsWith(TEXT("http://127.0.0.1:"), ESearchCase::IgnoreCase) ||
        Url.StartsWith(TEXT("http://localhost/"), ESearchCase::IgnoreCase) ||
        Url.StartsWith(TEXT("http://localhost:"), ESearchCase::IgnoreCase);
#else
    return false;
#endif
}
}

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
    CancelUpdateCheck();
    CancelAccountRequest();
#if !UE_BUILD_SHIPPING
    CancelCharacterRequest();
    ConfirmedCharacterIds.Reset();
    ActiveDevelopmentRoleId.Empty();
    ActiveDevelopmentCharacterName.Empty();
    ActiveDevelopmentCharacterLevel = 0;
    PendingDevelopmentRoleId.Empty();
    bDevelopmentTravelQueued = false;
#endif
    WebSessionToken.Empty();
    WebAccountName.Empty();
    AutoLoginNotice.Empty();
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
#if !UE_BUILD_SHIPPING
    if (UGameplayStatics::GetCurrentLevelName(LoadedWorld, true) ==
            TEXT("MistLand_World") && !ActiveDevelopmentRoleId.IsEmpty())
    {
        UE_LOG(LogTemp, Display,
            TEXT("MistLand Characters: mundo local carregado para %s, nivel %d (role_id %s; DEV local)."),
            *ActiveDevelopmentCharacterName, ActiveDevelopmentCharacterLevel,
            *ActiveDevelopmentRoleId);
    }
#endif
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

    // Every visit to Entry starts with a new real update check.
    // Login/registration are rendered only after a validated UpToDate result.
    SetUpdateStatus(EMistLandUpdateStatus::NotStarted,
        TEXT("Preparando verificacao de atualizacoes."));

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
        .Text(FText::FromString(TEXT("ATUALIZACAO DO JOGO")))
        .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 17))
        .ColorAndOpacity(FSlateColor(FLinearColor(0.84f, 0.80f, 0.90f, 1.0f)))
    ];

    Panel->AddSlot()
    .AutoHeight()
    .HAlign(HAlign_Center)
    .Padding(0.0f, 0.0f, 0.0f, 18.0f)
    [
        SNew(SThrobber)
        .Visibility_Lambda([WeakSelf = TWeakObjectPtr<UMistLandGameInstance>(this)]()
        {
            const UMistLandGameInstance* Instance = WeakSelf.Get();
            return Instance && Instance->UpdateStatus == EMistLandUpdateStatus::Checking
                ? EVisibility::Visible : EVisibility::Collapsed;
        })
    ];

    Panel->AddSlot()
    .AutoHeight()
    .HAlign(HAlign_Center)
    .Padding(0.0f, 0.0f, 0.0f, 20.0f)
    [
        SAssignNew(UpdateStatusWidget, STextBlock)
        .Text(FText::FromString(UpdateStatusMessage))
        .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 15))
        .ColorAndOpacity(FSlateColor(FLinearColor(0.91f, 0.87f, 0.95f, 1.0f)))
    ];

    Panel->AddSlot()
    .AutoHeight()
    .HAlign(HAlign_Center)
    .Padding(0.0f, 0.0f, 0.0f, 20.0f)
    [
        SNew(SButton)
        .Text(FText::FromString(TEXT("TENTAR VERIFICAR NOVAMENTE")))
        .ContentPadding(FMargin(20.0f, 9.0f))
        .Visibility_Lambda([WeakSelf = TWeakObjectPtr<UMistLandGameInstance>(this)]()
        {
            const UMistLandGameInstance* Instance = WeakSelf.Get();
            // The check runs on its own at startup. Manual retry is an
            // error-recovery action only, never part of the normal flow.
            return Instance &&
                Instance->UpdateStatus == EMistLandUpdateStatus::Failed
                ? EVisibility::Visible : EVisibility::Collapsed;
        })
        .OnClicked_Lambda([WeakSelf = TWeakObjectPtr<UMistLandGameInstance>(this)]()
        {
            if (UMistLandGameInstance* Instance = WeakSelf.Get())
            {
                Instance->BeginUpdateCheck();
            }
            return FReply::Handled();
        })
    ];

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
    UE_LOG(LogTemp, Display, TEXT("MistLand Boot: tela de verificacao de atualizacoes no Entry."));
    BeginUpdateCheck();
}

void UMistLandGameInstance::ShowAccountFrontEnd()
{
    // Never restore a credential before the patch/manifest check succeeds.
    ShowLoginPage();
    TryAutoLogin();
}

void UMistLandGameInstance::ClearAccountInputs()
{
    // Switching screens cancels an in-flight request and drops credentials.
    CancelAccountRequest();
    if (LoginPasswordInput.IsValid())
    {
        LoginPasswordInput->SetText(FText::GetEmpty());
    }
    if (RegisterPasswordInput.IsValid())
    {
        RegisterPasswordInput->SetText(FText::GetEmpty());
    }
    if (RegisterPasswordConfirmInput.IsValid())
    {
        RegisterPasswordConfirmInput->SetText(FText::GetEmpty());
    }

    LoginAccountInput.Reset();
    LoginPasswordInput.Reset();
    LoginFeedback.Reset();
    RegisterAccountInput.Reset();
    RegisterEmailInput.Reset();
    RegisterPasswordInput.Reset();
    RegisterPasswordConfirmInput.Reset();
    RegisterFeedback.Reset();
}

void UMistLandGameInstance::ReplaceFrontEndScreen(const TSharedRef<SWidget>& Screen)
{
    UWorld* World = GetWorld();
    UGameViewportClient* Viewport = FrontEndViewport.Get();
    if (!World || World->GetGameInstance() != this ||
        !Viewport || Viewport->GetGameInstance() != this ||
        UGameplayStatics::GetCurrentLevelName(World, true) != TEXT("Entry"))
    {
        return;
    }

    if (FrontEndWidget.IsValid())
    {
        Viewport->RemoveViewportWidgetContent(FrontEndWidget.ToSharedRef());
    }

    FrontEndWidget = Screen;
    UpdateStatusWidget.Reset();
    Viewport->AddViewportWidgetContent(Screen, 200);
}

void UMistLandGameInstance::ShowLoginPage()
{
    if (UpdateStatus != EMistLandUpdateStatus::UpToDate ||
        IsRunningDedicatedServer() || !FrontEndWidget.IsValid())
    {
        return;
    }

    ClearAccountInputs();
    ReplaceFrontEndScreen(BuildLoginPage());
    CharacterFrontEnd.Reset();
    UE_LOG(LogTemp, Display, TEXT("MistLand Boot: pagina de login exibida."));
}

#if !UE_BUILD_SHIPPING
void UMistLandGameInstance::ShowCharacterSelectionPreview()
{
    // A web login proves only web identity; the native LoginServer has not
    // validated world admission or returned a character list. C41 is a
    // clearly labeled local UI preview, never a fake character session.
    if (UpdateStatus != EMistLandUpdateStatus::UpToDate ||
        WebSessionToken.Len() != 64 ||
        !FrontEndWidget.IsValid() ||
        IsRunningDedicatedServer())
    {
        return;
    }

    UWorld* World = GetWorld();
    if (!World || World->GetGameInstance() != this ||
        !FrontEndWidget.IsValid() ||
        IsRunningDedicatedServer())
    {
        return;
    }

    CharacterFrontEnd = SNew(SMistLandCharacterFrontEnd)
        .OnBackClicked_Lambda([WeakSelf = TWeakObjectPtr<UMistLandGameInstance>(this)]()
        {
            if (UMistLandGameInstance* Instance = WeakSelf.Get())
            {
                Instance->ShowLoginPage();
            }
        })
        .OnCreateClicked_Lambda([WeakSelf = TWeakObjectPtr<UMistLandGameInstance>(this)](const FString& Name)
        {
            if (UMistLandGameInstance* Instance = WeakSelf.Get())
            {
                Instance->RequestCharacterCreate(Name);
            }
        })
        .OnEnterClicked_Lambda([WeakSelf = TWeakObjectPtr<UMistLandGameInstance>(this)](const FString& RoleId)
        {
            if (UMistLandGameInstance* Instance = WeakSelf.Get())
            {
                Instance->RequestCharacterEnter(RoleId);
            }
        });

    ReplaceFrontEndScreen(CharacterFrontEnd.ToSharedRef());
    UE_LOG(LogTemp, Display, TEXT("MistLand Boot: tela de selecao de personagem (DEV local)." ));
}
#endif

void UMistLandGameInstance::BeginUpdateCheck()
{
    CancelUpdateCheck();
    SetUpdateStatus(EMistLandUpdateStatus::Checking,
        TEXT("Verificando atualizacoes..."));

    FString ManifestUrl;
    if (GConfig)
    {
        GConfig->GetString(TEXT("MistLandUpdates"),
            TEXT("ManifestUrl"), ManifestUrl, GGameIni);
    }

    ManifestUrl.TrimStartAndEndInline();

#if !UE_BUILD_SHIPPING
    if (ManifestUrl.IsEmpty())
    {
        ManifestUrl = TEXT("http://127.0.0.1/api/mistland/manifest.php");
        UE_LOG(LogTemp, Warning,
            TEXT("MistLand Update: ManifestUrl ausente; usando endpoint local de desenvolvimento."));
    }
#endif

    if (ManifestUrl.IsEmpty())
    {
        SetUpdateStatus(EMistLandUpdateStatus::Failed,
            TEXT("Falha: URL de atualizacoes nao configurada."));
        return;
    }

    UE_LOG(LogTemp, Warning, TEXT("MistLand Update DEBUG: ManifestUrl = [%s]"), *ManifestUrl);

    if (!AllowedUpdateEndpoint(ManifestUrl))
    {
        SetUpdateStatus(EMistLandUpdateStatus::Failed,
            TEXT("Falha: a API deve usar HTTPS (HTTP so no localhost de desenvolvimento)."));
        return;
    }

    // Continue with the rest of the function...
    // (the rest of the original file content continues here)
}
