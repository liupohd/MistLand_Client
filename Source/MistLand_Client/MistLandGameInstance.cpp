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
    // Accept any http:// or https:// URL (plain HTTP allowed as requested).
    // Also accept URLs that start with // or have no scheme for robustness.
    FString Trimmed = Url;
    Trimmed.TrimStartAndEndInline();
    if (Trimmed.IsEmpty())
    {
        return false;
    }
    if (Trimmed.StartsWith(TEXT("https://"), ESearchCase::IgnoreCase) ||
        Trimmed.StartsWith(TEXT("http://"), ESearchCase::IgnoreCase) ||
        Trimmed.StartsWith(TEXT("//")))
    {
        return true;
    }
    // Last resort: if it looks like a host (contains a dot or is localhost/IP)
    if (Trimmed.Contains(TEXT(".")) || Trimmed.StartsWith(TEXT("localhost"), ESearchCase::IgnoreCase) ||
        Trimmed.StartsWith(TEXT("127.")))
    {
        return true;
    }
    return false;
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
        UGameplayStatics::GetCurrentLevelName(World, true) != TEXT("Entry"))
    {
        return;
    }

    ClearAccountInputs();
    TSharedRef<SMistLandCharacterFrontEnd> Screen =
        SNew(SMistLandCharacterFrontEnd)
        .AccountName(WebAccountName)
        .OnReturnToLogin(FSimpleDelegate::CreateUObject(
            this, &UMistLandGameInstance::LogoutWebAccount))
        .OnAppearanceEdited(FMistLandAppearanceEdited::CreateUObject(
            this, &UMistLandGameInstance::HandleAppearanceEdited))
        .OnCreateCharacter(FMistLandCreateCharacterRequested::CreateUObject(
            this, &UMistLandGameInstance::CreateTestCharacter))
        .OnEnterTestWorld(FMistLandEnterTestWorldRequested::CreateUObject(
            this, &UMistLandGameInstance::EnterSelectedTestWorld))
        .OnRefreshCharacterList(FMistLandRefreshCharacterListRequested::CreateUObject(
            this, &UMistLandGameInstance::RequestCharacterList));

    CharacterFrontEnd = Screen;
    ReplaceFrontEndScreen(Screen);
    ConfirmedCharacterIds.Reset();
    ActiveDevelopmentRoleId.Empty();
    ActiveDevelopmentCharacterName.Empty();
    ActiveDevelopmentCharacterLevel = 0;
    PendingDevelopmentRoleId.Empty();
    RequestCharacterList();
    UE_LOG(LogTemp, Display,
        TEXT("MistLand Characters: solicitando personagens persistidos da conta."));
}
void UMistLandGameInstance::HandleAppearanceEdited(
    const FMistLandAppearanceProfile& Edited)
{
    UWorld* World = GetWorld();
    if (!World || IsRunningDedicatedServer() ||
        UGameplayStatics::GetCurrentLevelName(World, true) != TEXT("Entry"))
    {
        return;
    }

    UMistLandAppearanceComponent* Component =
        PreviewAppearanceComponent.Get();
    if (!IsValid(Component))
    {
        // Component is attached to the actual MetaHuman preview BP when
        // the character scene exists. No fake mesh for the Engine Entry map.
        for (TActorIterator<AActor> It(World); It; ++It)
        {
            if (UMistLandAppearanceComponent* Found =
                It->FindComponentByClass<UMistLandAppearanceComponent>())
            {
                PreviewAppearanceComponent = Found;
                Component = Found;
                break;
            }
        }
    }

    if (IsValid(Component))
    {
        Component->ApplyAppearance(Edited);
    }
}
FString UMistLandGameInstance::GetCharacterApiUrl() const
{
    FString Url;
    if (GConfig)
    {
        GConfig->GetString(TEXT("MistLandCharacters"), TEXT("CharacterApiUrl"),
            Url, GGameIni);
    }
    Url.TrimStartAndEndInline();
    if (Url.IsEmpty())
    {
        // This path is deliberately compiled only in non-Shipping builds.
        Url = TEXT("http://127.0.0.1/api/mistland/character.php");
    }
    return Url;
}

void UMistLandGameInstance::CancelCharacterRequest()
{
    if (CharacterRequest.IsValid())
    {
        CharacterRequest->OnProcessRequestComplete().Unbind();
        CharacterRequest->CancelRequest();
        CharacterRequest.Reset();
    }
    PendingDevelopmentRoleId.Empty();
}

void UMistLandGameInstance::RequestCharacterList()
{
    if (WebSessionToken.Len() != 64 || !CharacterFrontEnd.IsValid())
    {
        return;
    }
    TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
    SendCharacterRequest(ECharacterRequestKind::List, Body);
}

void UMistLandGameInstance::CreateTestCharacter(
    int32 Slot, const FString& Name, int32 ClassId, int32 BodyType)
{
    if (WebSessionToken.Len() != 64 || !CharacterFrontEnd.IsValid() ||
        Slot < 0 || Slot >= 7 ||
        ClassId < 0 || ClassId >= 5 ||
        BodyType < 0 || BodyType > 1)
    {
        return;
    }

    TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
    Body->SetNumberField(TEXT("slot"), Slot);
    Body->SetStringField(TEXT("name"), Name);
    Body->SetNumberField(TEXT("class_id"), ClassId);
    Body->SetNumberField(TEXT("body_type"), BodyType);
    SendCharacterRequest(ECharacterRequestKind::Create, Body);
}

void UMistLandGameInstance::EnterSelectedTestWorld(const FString& RoleId)
{
    // Only an account-owned ID returned by the real game database may travel.
    // This is local development, never native WorldServer authorization.
    if (WebSessionToken.IsEmpty() || RoleId.IsEmpty() ||
        !ConfirmedCharacterIds.Contains(RoleId))
    {
        if (CharacterFrontEnd.IsValid())
        {
            CharacterFrontEnd->SetServiceStatus(
                TEXT("Selecione um personagem REAL da sua conta primeiro."));
        }
        return;
    }

    UWorld* World = GetWorld();
    if (!World || World->GetNetMode() != NM_Standalone ||
        UGameplayStatics::GetCurrentLevelName(World, true) != TEXT("Entry"))
    {
        UE_LOG(LogTemp, Warning,
            TEXT("MistLand Characters: modo de entrada local invalido (Entry/Standalone)."));
        if (CharacterFrontEnd.IsValid())
        {
            CharacterFrontEnd->SetServiceStatus(
                TEXT("Entrada local exige Play Offline / Standalone no mapa Entry."));
        }
        return;
    }

    if (bDevelopmentTravelQueued || !PendingDevelopmentRoleId.IsEmpty())
    {
        return;
    }
    if (CharacterRequest.IsValid())
    {
        CharacterFrontEnd->SetServiceStatus(
            TEXT("Aguarde a consulta atual antes de entrar."));
        return;
    }
    if (UpdateStatus != EMistLandUpdateStatus::UpToDate)
    {
        CharacterFrontEnd->SetServiceStatus(
            TEXT("Verificacao de atualizacoes ainda nao concluida."));
        return;
    }

    // Fresh ownership check through the authenticated web session.
    // It cannot authorize joining the dedicated WorldServer.
    PendingDevelopmentRoleId = RoleId;
    CharacterFrontEnd->SetServiceStatus(
        TEXT("Confirmando personagem da conta no banco do jogo..."));
    TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
    Body->SetStringField(TEXT("role_id"), RoleId);
    SendCharacterRequest(ECharacterRequestKind::Select, Body);
}

void UMistLandGameInstance::SendCharacterRequest(
    ECharacterRequestKind Kind, const TSharedRef<FJsonObject>& Body)
{
    UWorld* World = GetWorld();
    if (!World || IsRunningDedicatedServer() ||
        World->GetNetMode() != NM_Standalone ||
        UpdateStatus != EMistLandUpdateStatus::UpToDate ||
        UGameplayStatics::GetCurrentLevelName(World, true) != TEXT("Entry") ||
        WebSessionToken.Len() != 64 || !CharacterFrontEnd.IsValid())
    {
        if (Kind == ECharacterRequestKind::Select)
        {
            PendingDevelopmentRoleId.Empty();
        }
        return;
    }
    if (CharacterRequest.IsValid())
    {
        CharacterFrontEnd->SetServiceStatus(
            TEXT("Aguarde a resposta anterior do servidor."));
        return;
    }
    const FString Url = GetCharacterApiUrl();
    if (!AllowedUpdateEndpoint(Url))
    {
        CharacterFrontEnd->SetServiceStatus(
            TEXT("API de personagens nao configurada ou HTTPS necessario."));
        return;
    }

    Body->SetStringField(TEXT("session_token"), WebSessionToken);
    FString Serialized;
    TSharedRef<TJsonWriter<>> Writer =
        TJsonWriterFactory<>::Create(&Serialized);
    if (!FJsonSerializer::Serialize(Body, Writer))
    {
        CharacterFrontEnd->SetServiceStatus(
            TEXT("Falha ao preparar a requisicao de personagem."));
        return;
    }

    TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request =
        FHttpModule::Get().CreateRequest();
    Request->SetURL(Url + (Url.Contains(TEXT("?")) ? TEXT("&") : TEXT("?")) +
        (Kind == ECharacterRequestKind::Create ? TEXT("action=create") :
         Kind == ECharacterRequestKind::Select ? TEXT("action=select") :
         TEXT("action=list")));
    Request->SetVerb(TEXT("POST"));
    Request->SetHeader(TEXT("Content-Type"), TEXT("application/json; charset=utf-8"));
    Request->SetHeader(TEXT("Accept"), TEXT("application/json"));
    Request->SetContentAsString(Serialized);
    Request->SetTimeout(15.0f);

    const TWeakObjectPtr<UMistLandGameInstance> WeakSelf(this);
    Request->OnProcessRequestComplete().BindLambda(
        [WeakSelf, Kind](FHttpRequestPtr Finished,
                            FHttpResponsePtr Response, bool bSucceeded)
        {
            UMistLandGameInstance* Instance = WeakSelf.Get();
            if (!Instance ||
                Instance->BootPhase == EMistLandBootPhase::ShuttingDown)
            {
                return;
            }
            const int32 Code = Response.IsValid() ?
                Response->GetResponseCode() : 0;
            const FString ResponseJson =
                Response.IsValid() && Response->GetContent().Num() <= 32768
                    ? Response->GetContentAsString() : FString();
            Instance->CharacterRequest.Reset();
            Instance->ProcessCharacterResponse(
                Kind, bSucceeded, Code, ResponseJson);
        });

    CharacterRequest = Request;
    if (!Request->ProcessRequest())
    {
        CancelCharacterRequest();
        CharacterFrontEnd->SetServiceStatus(
            TEXT("Nao foi possivel conectar a API de personagens."));
    }
}

void UMistLandGameInstance::ProcessCharacterResponse(
    ECharacterRequestKind Kind, bool bTransportOk, int32 HttpCode, const FString& Body)
{
    // Consume pending selection on every path, including HTTP/JSON failures.
    const FString RequestedRoleId =
        Kind == ECharacterRequestKind::Select
            ? MoveTemp(PendingDevelopmentRoleId) : FString();
    PendingDevelopmentRoleId.Empty();

    if (!CharacterFrontEnd.IsValid() ||
        WebSessionToken.Len() != 64 ||
        !GetWorld() ||
        UGameplayStatics::GetCurrentLevelName(GetWorld(), true) != TEXT("Entry"))
    {
        return;
    }
    if (!bTransportOk)
    {
        CharacterFrontEnd->SetServiceStatus(
            TEXT("Falha de rede ao consultar personagens. Verifique Apache e MySQL."));
        return;
    }

    TSharedPtr<FJsonObject> Result;
    TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Body);
    if (!FJsonSerializer::Deserialize(Reader, Result) || !Result.IsValid())
    {
        CharacterFrontEnd->SetServiceStatus(
            TEXT("Resposta JSON invalida do servidor de personagens."));
        return;
    }
    bool bOk = false;
    FString Code;
    if (!Result->TryGetBoolField(TEXT("ok"), bOk) ||
        !Result->TryGetStringField(TEXT("code"), Code))
    {
        CharacterFrontEnd->SetServiceStatus(
            TEXT("Resposta incompleta do servidor de personagens."));
        return;
    }

    if (Kind == ECharacterRequestKind::Create &&
        HttpCode == 201 && bOk && Code == TEXT("created"))
    {
        CharacterFrontEnd->SetServiceStatus(
            TEXT("Personagem gravado no MySQL. Atualizando lista..."));
        RequestCharacterList();
        return;
    }

    if (Kind == ECharacterRequestKind::List &&
        HttpCode == 200 && bOk && Code == TEXT("characters"))
    {
        int32 FreeSlots = 0;
        int32 UnlockedVip = 0;
        const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
        if (!Result->TryGetNumberField(TEXT("free_slots"), FreeSlots) ||
            !Result->TryGetNumberField(TEXT("vip_slots_unlocked"), UnlockedVip) ||
            !Result->TryGetArrayField(TEXT("characters"), Rows) ||
            FreeSlots != 4 || UnlockedVip < 0 || UnlockedVip > 3 ||
            !Rows || Rows->Num() > 7)
        {
            CharacterFrontEnd->SetServiceStatus(
                TEXT("Lista com formato ou privilegios invalidos."));
            return;
        }

        TArray<FMistLandCharacterEntry> Parsed;
        TSet<FString> AcceptedRoles;
        TSet<int32> AcceptedSlots;
        for (const TSharedPtr<FJsonValue>& Value : *Rows)
        {
            if (!Value.IsValid() || Value->Type != EJson::Object)
            {
                CharacterFrontEnd->SetServiceStatus(
                    TEXT("Dados de personagem invalidos."));
                return;
            }

            const TSharedPtr<FJsonObject> Row = Value->AsObject();
            FMistLandCharacterEntry Entry;
            if (!Row.IsValid() ||
                !Row->TryGetStringField(TEXT("role_id"), Entry.RoleId) ||
                !Row->TryGetStringField(TEXT("name"), Entry.Name) ||
                !Row->TryGetNumberField(TEXT("slot"), Entry.Slot) ||
                !Row->TryGetNumberField(TEXT("class_id"), Entry.ClassId) ||
                !Row->TryGetNumberField(TEXT("body_type"), Entry.BodyType) ||
                !Row->TryGetNumberField(TEXT("level"), Entry.Level) ||
                Entry.RoleId.IsEmpty() || !Entry.RoleId.IsNumeric() ||
                Entry.Name.IsEmpty() || Entry.Name.Len() > 24 ||
                Entry.Slot < 0 || Entry.Slot >= 4 + UnlockedVip ||
                Entry.ClassId < 0 || Entry.ClassId > 4 ||
                Entry.BodyType < 0 || Entry.BodyType > 1 ||
                Entry.Level < 1 || AcceptedRoles.Contains(Entry.RoleId) ||
                AcceptedSlots.Contains(Entry.Slot))
            {
                CharacterFrontEnd->SetServiceStatus(
                    TEXT("Lista de personagens rejeitada por dados invalidos."));
                return;
            }
            AcceptedRoles.Add(Entry.RoleId);
            AcceptedSlots.Add(Entry.Slot);
            Parsed.Add(MoveTemp(Entry));
        }

        ConfirmedCharacterIds = MoveTemp(AcceptedRoles);
        CharacterFrontEnd->SetCharacters(Parsed, UnlockedVip);
        if (!AutoLoginNotice.IsEmpty())
        {
            // Do not conceal a failed save when switching from login to
            // selection; the player can continue with the current session.
            CharacterFrontEnd->SetServiceStatus(AutoLoginNotice);
        }
        return;
    }

    if (Kind == ECharacterRequestKind::Select &&
        HttpCode == 200 && bOk && Code == TEXT("selected"))
    {
        const TSharedPtr<FJsonObject>* Selected = nullptr;
        FString ConfirmedId;
        FString ConfirmedName;
        int32 ConfirmedLevel = 0;
        if (!Result->TryGetObjectField(TEXT("character"), Selected) ||
            !Selected || !Selected->IsValid() ||
            !(*Selected)->TryGetStringField(TEXT("role_id"), ConfirmedId) ||
            !(*Selected)->TryGetStringField(TEXT("name"), ConfirmedName) ||
            !(*Selected)->TryGetNumberField(TEXT("level"), ConfirmedLevel) ||
            RequestedRoleId.IsEmpty() || RequestedRoleId != ConfirmedId ||
            !ConfirmedCharacterIds.Contains(ConfirmedId) ||
            ConfirmedName.IsEmpty() || ConfirmedName.Len() > 24 ||
            ConfirmedLevel < 1 || bDevelopmentTravelQueued)
        {
            CharacterFrontEnd->SetServiceStatus(
                TEXT("Confirmacao do personagem inconsistente. Recarregue a lista."));
            return;
        }
        UWorld* World = GetWorld();
        if (!World || World->GetNetMode() != NM_Standalone ||
            UGameplayStatics::GetCurrentLevelName(World, true) != TEXT("Entry") ||
            WebSessionToken.Len() != 64)
        {
            CharacterFrontEnd->SetServiceStatus(
                TEXT("Entrada cancelada: sessao ou mundo local mudou."));
            return;
        }
        ActiveDevelopmentRoleId = ConfirmedId;
        ActiveDevelopmentCharacterName = ConfirmedName;
        ActiveDevelopmentCharacterLevel = ConfirmedLevel;
        bDevelopmentTravelQueued = true;
        CharacterFrontEnd->SetServiceStatus(
            FString::Printf(TEXT("Entrando com %s (Nivel %d) no mundo Manny..."),
                *ConfirmedName, ConfirmedLevel));

        // Travel outside the HTTP/Slate callback; never unload widgets here.
        World->GetTimerManager().SetTimerForNextTick(
            FTimerDelegate::CreateUObject(
                this, &UMistLandGameInstance::EnterWorldForDevelopment));
        return;
    }

    FString Error = TEXT("Nao foi possivel concluir a operacao com personagens.");
    if (HttpCode == 401)
    {
        Error = TEXT("Sessao expirou. Saia e entre novamente para renovar.");
        ConfirmedCharacterIds.Reset();
    }
    else if (HttpCode == 403)
        Error = TEXT("Este slot VIP nao foi desbloqueado.");
    else if (HttpCode == 409)
        Error = TEXT("Nome ou slot ja ocupado. Escolha outro.");
    else if (HttpCode == 422)
        Error = TEXT("Nome invalido: use 3 a 24 letras/numeros e _. ");
    else if (HttpCode == 503 && Code == TEXT("character_migration_required"))
        Error = TEXT("Tabelas de personagem ausentes. Importe MistLand_Server/sql/migrations/002_characters.sql no MySQL.");
    else if (HttpCode == 503 && Code == TEXT("game_database_not_configured"))
        Error = TEXT("Configure htdocs/api/mistland/characters.local.php para usar dbname=mistland.");
    else if (HttpCode == 503 && Code == TEXT("game_database_wrong_schema"))
        Error = TEXT("Banco errado em characters.local.php: use mistland, nao mistland_auth.");
    else if (HttpCode == 503 && Code == TEXT("game_database_connection_failed"))
        Error = TEXT("Nao conectou ao banco mistland. Verifique XAMPP, usuario e senha de characters.local.php.");
    else if (HttpCode == 503 && Code == TEXT("auth_database_not_configured"))
        Error = TEXT("Configure accounts.local.php para acessar mistland_auth.");
    else if (HttpCode == 503 && Code == TEXT("auth_database_wrong_schema"))
        Error = TEXT("Banco de login incorreto: accounts.local.php deve apontar para mistland_auth.");
    else if (HttpCode == 503)
        Error = TEXT("API de personagem falhou. Confirme SQL 002_characters e characters.local.php; clique em Recarregar.");
    else if (HttpCode == 404 && Code == TEXT("character_not_found"))
    {
        Error = TEXT("Personagem removido ou nao pertence a esta conta. Recarregue a lista.");
        ConfirmedCharacterIds.Reset();
    }
    else if (HttpCode == 404)
        Error = TEXT("API character.php nao encontrada no site.");
    CharacterFrontEnd->SetServiceStatus(Error);
}
#endif

void UMistLandGameInstance::ShowRegistrationPage()
{
    if (UpdateStatus != EMistLandUpdateStatus::UpToDate ||
        IsRunningDedicatedServer() || !FrontEndWidget.IsValid())
    {
        return;
    }

    ClearAccountInputs();
    ReplaceFrontEndScreen(BuildRegistrationPage());
    UE_LOG(LogTemp, Display, TEXT("MistLand Boot: pagina de cadastro exibida."));
}

TSharedRef<SWidget> UMistLandGameInstance::BuildLoginPage()
{
    return SNew(SBorder)
        .BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
        .BorderBackgroundColor(FLinearColor(0.042f, 0.018f, 0.075f, 1.0f))
        .HAlign(HAlign_Center)
        .VAlign(VAlign_Center)
        [
            SNew(SBox)
            .WidthOverride(460.0f)
            [
                SNew(SBorder)
                .BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
                .BorderBackgroundColor(FLinearColor(0.12f, 0.065f, 0.18f, 1.0f))
                .Padding(FMargin(37.0f, 32.0f))
                [
                    SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                    .Padding(0.0f, 0.0f, 0.0f, 9.0f)
                    [
                        SNew(STextBlock)
                        .Text(FText::FromString(TEXT("MISTLAND")))
                        .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 47))
                        .ColorAndOpacity(FSlateColor(FLinearColor(
                            0.91f, 0.72f, 0.36f, 1.0f)))
                    ]
                    + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                    .Padding(0.0f, 0.0f, 0.0f, 25.0f)
                    [
                        SNew(STextBlock)
                        .Text(FText::FromString(TEXT("ENTRAR NA SUA CONTA")))
                        .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 17))
                        .ColorAndOpacity(FSlateColor(FLinearColor(
                            0.86f, 0.82f, 0.92f, 1.0f)))
                    ]
                    + SVerticalBox::Slot().AutoHeight()
                    .Padding(0.0f, 0.0f, 0.0f, 6.0f)
                    [
                        SNew(STextBlock)
                        .Text(FText::FromString(TEXT("USUARIO OU E-MAIL")))
                        .ColorAndOpacity(FSlateColor(FLinearColor(
                            0.91f, 0.72f, 0.36f, 1.0f)))
                    ]
                    + SVerticalBox::Slot().AutoHeight()
                    .Padding(0.0f, 0.0f, 0.0f, 17.0f)
                    [
                        SAssignNew(LoginAccountInput, SEditableTextBox)
                        .HintText(FText::FromString(TEXT("Digite sua conta")))
                        .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 15))
                    ]
                    + SVerticalBox::Slot().AutoHeight()
                    .Padding(0.0f, 0.0f, 0.0f, 6.0f)
                    [
                        SNew(STextBlock)
                        .Text(FText::FromString(TEXT("SENHA")))
                        .ColorAndOpacity(FSlateColor(FLinearColor(
                            0.91f, 0.72f, 0.36f, 1.0f)))
                    ]
                    + SVerticalBox::Slot().AutoHeight()
                    .Padding(0.0f, 0.0f, 0.0f, 20.0f)
                    [
                        SAssignNew(LoginPasswordInput, SEditableTextBox)
                        .HintText(FText::FromString(TEXT("Digite sua senha")))
                        .IsPassword(true)
                        .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 15))
                    ]
                    + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)
                    .Padding(0.0f, 0.0f, 0.0f, 15.0f)
                    [
                        SNew(SCheckBox)
                        .IsEnabled(!!PLATFORM_WINDOWS)
                        .IsChecked_Lambda([this]()
                        {
                            return bRememberAccount ?
                                ECheckBoxState::Checked : ECheckBoxState::Unchecked;
                        })
                        .OnCheckStateChanged_Lambda([this](ECheckBoxState State)
                        {
                            bRememberAccount = State == ECheckBoxState::Checked;
                        })
                        [
                            SNew(STextBlock)
                            .Text(FText::FromString(TEXT("Manter conectado neste PC (30 dias)")))
                        ]
                    ]
                    + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Fill)
                    .Padding(0.0f, 0.0f, 0.0f, 12.0f)
                    [
                        SNew(SButton)
                        .Text(FText::FromString(TEXT("ENTRAR")))
                        .HAlign(HAlign_Center)
                        .ContentPadding(FMargin(22.0f, 13.0f))
                        .ButtonColorAndOpacity(FLinearColor(0.59f, 0.37f, 0.74f, 1.0f))
                        .OnClicked_Lambda([WeakSelf = TWeakObjectPtr<UMistLandGameInstance>(this)]()
                        {
                            if (UMistLandGameInstance* Instance = WeakSelf.Get())
                            {
                                Instance->SubmitLoginForm();
                            }
                            return FReply::Handled();
                        })
                    ]
                    + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Fill)
                    .Padding(0.0f, 0.0f, 0.0f, 15.0f)
                    [
                        SNew(SButton)
                        .Text(FText::FromString(TEXT("CRIAR CONTA")))
                        .HAlign(HAlign_Center)
                        .ContentPadding(FMargin(22.0f, 11.0f))
                        .OnClicked_Lambda([WeakSelf = TWeakObjectPtr<UMistLandGameInstance>(this)]()
                        {
                            if (UMistLandGameInstance* Instance = WeakSelf.Get())
                            {
                                Instance->ShowRegistrationPage();
                            }
                            return FReply::Handled();
                        })
                    ]
                    + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                    .Padding(0.0f, 0.0f, 0.0f, 18.0f)
                    [
                        SAssignNew(LoginFeedback, STextBlock)
                        .Text(FText::FromString(
                            TEXT("Autenticacao sera conectada ao LoginServer.")))
                        .AutoWrapText(true)
                        .Justification(ETextJustify::Center)
                        .ColorAndOpacity(FSlateColor(FLinearColor(
                            0.75f, 0.72f, 0.83f, 1.0f)))
                    ]
                ]
            ]
        ];
}

TSharedRef<SWidget> UMistLandGameInstance::BuildRegistrationPage()
{
    return SNew(SBorder)
        .BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
        .BorderBackgroundColor(FLinearColor(0.042f, 0.018f, 0.075f, 1.0f))
        .HAlign(HAlign_Center)
        .VAlign(VAlign_Center)
        [
            SNew(SBox)
            .WidthOverride(480.0f)
            [
                SNew(SBorder)
                .BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
                .BorderBackgroundColor(FLinearColor(0.12f, 0.065f, 0.18f, 1.0f))
                .Padding(FMargin(37.0f, 27.0f))
                [
                    SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                    .Padding(0.0f, 0.0f, 0.0f, 8.0f)
                    [
                        SNew(STextBlock)
                        .Text(FText::FromString(TEXT("MISTLAND")))
                        .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 44))
                        .ColorAndOpacity(FSlateColor(FLinearColor(
                            0.91f, 0.72f, 0.36f, 1.0f)))
                    ]
                    + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                    .Padding(0.0f, 0.0f, 0.0f, 21.0f)
                    [
                        SNew(STextBlock)
                        .Text(FText::FromString(TEXT("CRIAR UMA NOVA CONTA")))
                        .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 17))
                        .ColorAndOpacity(FSlateColor(FLinearColor(
                            0.86f, 0.82f, 0.92f, 1.0f)))
                    ]
                    + SVerticalBox::Slot().AutoHeight()
                    .Padding(0.0f, 0.0f, 0.0f, 6.0f)
                    [
                        SNew(STextBlock)
                        .Text(FText::FromString(TEXT("USUARIO")))
                        .ColorAndOpacity(FSlateColor(FLinearColor(0.91f, 0.72f, 0.36f, 1.0f)))
                    ]
                    + SVerticalBox::Slot().AutoHeight()
                    .Padding(0.0f, 0.0f, 0.0f, 12.0f)
                    [
                        SAssignNew(RegisterAccountInput, SEditableTextBox)
                        .HintText(FText::FromString(TEXT("Escolha um nome de usuario")))
                    ]
                    + SVerticalBox::Slot().AutoHeight()
                    .Padding(0.0f, 0.0f, 0.0f, 6.0f)
                    [
                        SNew(STextBlock)
                        .Text(FText::FromString(TEXT("E-MAIL")))
                        .ColorAndOpacity(FSlateColor(FLinearColor(0.91f, 0.72f, 0.36f, 1.0f)))
                    ]
                    + SVerticalBox::Slot().AutoHeight()
                    .Padding(0.0f, 0.0f, 0.0f, 12.0f)
                    [
                        SAssignNew(RegisterEmailInput, SEditableTextBox)
                        .HintText(FText::FromString(TEXT("voce@exemplo.com")))
                    ]
                    + SVerticalBox::Slot().AutoHeight()
                    .Padding(0.0f, 0.0f, 0.0f, 6.0f)
                    [
                        SNew(STextBlock)
                        .Text(FText::FromString(TEXT("SENHA")))
                        .ColorAndOpacity(FSlateColor(FLinearColor(0.91f, 0.72f, 0.36f, 1.0f)))
                    ]
                    + SVerticalBox::Slot().AutoHeight()
                    .Padding(0.0f, 0.0f, 0.0f, 12.0f)
                    [
                        SAssignNew(RegisterPasswordInput, SEditableTextBox)
                        .HintText(FText::FromString(TEXT("Minimo de 8 caracteres")))
                        .IsPassword(true)
                    ]
                    + SVerticalBox::Slot().AutoHeight()
                    .Padding(0.0f, 0.0f, 0.0f, 6.0f)
                    [
                        SNew(STextBlock)
                        .Text(FText::FromString(TEXT("CONFIRMAR SENHA")))
                        .ColorAndOpacity(FSlateColor(FLinearColor(0.91f, 0.72f, 0.36f, 1.0f)))
                    ]
                    + SVerticalBox::Slot().AutoHeight()
                    .Padding(0.0f, 0.0f, 0.0f, 19.0f)
                    [
                        SAssignNew(RegisterPasswordConfirmInput, SEditableTextBox)
                        .HintText(FText::FromString(TEXT("Repita a senha")))
                        .IsPassword(true)
                    ]
                    + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Fill)
                    .Padding(0.0f, 0.0f, 0.0f, 12.0f)
                    [
                        SNew(SButton)
                        .Text(FText::FromString(TEXT("CADASTRAR")))
                        .HAlign(HAlign_Center)
                        .ContentPadding(FMargin(22.0f, 13.0f))
                        .ButtonColorAndOpacity(FLinearColor(0.59f, 0.37f, 0.74f, 1.0f))
                        .OnClicked_Lambda([WeakSelf = TWeakObjectPtr<UMistLandGameInstance>(this)]()
                        {
                            if (UMistLandGameInstance* Instance = WeakSelf.Get())
                            {
                                Instance->SubmitRegistrationForm();
                            }
                            return FReply::Handled();
                        })
                    ]
                    + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Fill)
                    .Padding(0.0f, 0.0f, 0.0f, 14.0f)
                    [
                        SNew(SButton)
                        .Text(FText::FromString(TEXT("VOLTAR PARA LOGIN")))
                        .HAlign(HAlign_Center)
                        .ContentPadding(FMargin(22.0f, 11.0f))
                        .OnClicked_Lambda([WeakSelf = TWeakObjectPtr<UMistLandGameInstance>(this)]()
                        {
                            if (UMistLandGameInstance* Instance = WeakSelf.Get())
                            {
                                Instance->ShowLoginPage();
                            }
                            return FReply::Handled();
                        })
                    ]
                    + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                    [
                        SAssignNew(RegisterFeedback, STextBlock)
                        .Text(FText::FromString(
                            TEXT("Registro ainda nao conectado ao servidor de contas.")))
                        .AutoWrapText(true)
                        .Justification(ETextJustify::Center)
                        .ColorAndOpacity(FSlateColor(FLinearColor(
                            0.75f, 0.72f, 0.83f, 1.0f)))
                    ]
                ]
            ]
        ];
}

void UMistLandGameInstance::SubmitLoginForm()
{
    if (UpdateStatus != EMistLandUpdateStatus::UpToDate ||
        !LoginFeedback.IsValid() || !LoginAccountInput.IsValid() ||
        !LoginPasswordInput.IsValid() || AccountRequest.IsValid())
    {
        return;
    }

    const FString Identifier = LoginAccountInput->GetText().ToString().TrimStartAndEnd();
    const FString Password = LoginPasswordInput->GetText().ToString();
    if (Identifier.IsEmpty() || Password.IsEmpty())
    {
        LoginFeedback->SetText(FText::FromString(
            TEXT("Preencha o usuario e a senha.")));
        return;
    }

    TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
    Body->SetStringField(TEXT("identifier"), Identifier);
    Body->SetStringField(TEXT("password"), Password);
    Body->SetBoolField(TEXT("remember"), bRememberAccount);
    LoginFeedback->SetText(FText::FromString(TEXT("Conectando ao site MistLand...")));
    SendAccountRequest(false, Body);
    LoginPasswordInput->SetText(FText::GetEmpty());
}

void UMistLandGameInstance::SubmitRegistrationForm()
{
    if (UpdateStatus != EMistLandUpdateStatus::UpToDate ||
        !RegisterFeedback.IsValid() || !RegisterAccountInput.IsValid() ||
        !RegisterEmailInput.IsValid() || !RegisterPasswordInput.IsValid() ||
        !RegisterPasswordConfirmInput.IsValid() || AccountRequest.IsValid())
    {
        return;
    }

    const FString Account = RegisterAccountInput->GetText().ToString().TrimStartAndEnd();
    const FString Email = RegisterEmailInput->GetText().ToString().TrimStartAndEnd();
    const FString Password = RegisterPasswordInput->GetText().ToString();
    const FString Confirmation = RegisterPasswordConfirmInput->GetText().ToString();

    if (Account.Len() < 3 || Account.Len() > 24)
    {
        RegisterFeedback->SetText(FText::FromString(
            TEXT("O usuario deve ter entre 3 e 24 caracteres.")));
        return;
    }
    for (const TCHAR Char : Account)
    {
        const bool bValid = (Char >= TEXT('a') && Char <= TEXT('z')) ||
            (Char >= TEXT('A') && Char <= TEXT('Z')) ||
            (Char >= TEXT('0') && Char <= TEXT('9')) || Char == TEXT('_');
        if (!bValid)
        {
            RegisterFeedback->SetText(FText::FromString(
                TEXT("Use letras, numeros e underline no usuario.")));
            return;
        }
    }

    if (!Email.Contains(TEXT("@")) || !Email.Contains(TEXT(".")) ||
        Email.Len() > 254)
    {
        RegisterFeedback->SetText(FText::FromString(
            TEXT("Informe um endereco de e-mail valido.")));
        return;
    }
    if (Password.Len() < 8 || Password.Len() > 72)
    {
        RegisterFeedback->SetText(FText::FromString(
            TEXT("A senha deve ter entre 8 e 72 caracteres.")));
        return;
    }
    if (Password != Confirmation)
    {
        RegisterFeedback->SetText(FText::FromString(
            TEXT("As senhas nao coincidem.")));
        return;
    }

    TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
    Body->SetStringField(TEXT("username"), Account);
    Body->SetStringField(TEXT("email"), Email);
    Body->SetStringField(TEXT("password"), Password);
    RegisterFeedback->SetText(FText::FromString(TEXT("Criando conta no site MistLand...")));
    SendAccountRequest(true, Body);
    RegisterPasswordInput->SetText(FText::GetEmpty());
    RegisterPasswordConfirmInput->SetText(FText::GetEmpty());
}

FString UMistLandGameInstance::GetAccountApiUrl() const
{
    FString ApiUrl;
    if (GConfig)
    {
        GConfig->GetString(TEXT("MistLandAccounts"), TEXT("AccountApiUrl"),
            ApiUrl, GGameIni);
    }
    ApiUrl.TrimStartAndEndInline();
#if !UE_BUILD_SHIPPING
    if (ApiUrl.IsEmpty())
    {
        ApiUrl = TEXT("http://127.0.0.1/api/mistland/account.php");
    }
#endif
    return ApiUrl;
}

void UMistLandGameInstance::TryAutoLogin()
{
#if PLATFORM_WINDOWS
    if (UpdateStatus != EMistLandUpdateStatus::UpToDate ||
        IsRunningDedicatedServer() || AccountRequest.IsValid() ||
        !LoginFeedback.IsValid())
    {
        return;
    }

    const FString Url = GetAccountApiUrl();
    if (!AllowedUpdateEndpoint(Url))
    {
        return;
    }

    const FString Refresh = MistLandRememberMe::Load(Url);
    if (Refresh.IsEmpty())
    {
        UE_LOG(LogTemp, Display,
            TEXT("MistLand AutoLogin: nenhuma credencial local disponivel; login manual."));
        return;
    }

    UE_LOG(LogTemp, Display,
        TEXT("MistLand AutoLogin: credencial local encontrada; tentando restaurar sessao."));
    TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
    Body->SetStringField(TEXT("refresh_token"), Refresh);
    LoginFeedback->SetText(FText::FromString(
        TEXT("Restaurando sua sessao automaticamente...")));
    SendAccountRequest(false, Body, true);
#endif
}

void UMistLandGameInstance::LogoutWebAccount()
{
    const FString Url = GetAccountApiUrl();
    const FString Refresh = MistLandRememberMe::Load(Url);
    MistLandRememberMe::Forget(Url);
    WebSessionToken.Empty();
    WebAccountName.Empty();
    AutoLoginNotice.Empty();
#if !UE_BUILD_SHIPPING
    CancelCharacterRequest();
    ConfirmedCharacterIds.Reset();
    ActiveDevelopmentRoleId.Empty();
    ActiveDevelopmentCharacterName.Empty();
    ActiveDevelopmentCharacterLevel = 0;
    PendingDevelopmentRoleId.Empty();
    bDevelopmentTravelQueued = false;
#endif
    ShowLoginPage();

    // Revoke the remote refresh credential as well, when online. This is a
    // best-effort POST, not a blocker for clearing local login state.
    if (Refresh.IsEmpty() || !AllowedUpdateEndpoint(Url))
    {
        return;
    }
    TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
    Body->SetStringField(TEXT("refresh_token"), Refresh);
    FString Json;
    TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Json);
    if (!FJsonSerializer::Serialize(Body, Writer))
    {
        return;
    }
    TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request =
        FHttpModule::Get().CreateRequest();
    Request->SetURL(Url + (Url.Contains(TEXT("?")) ?
        TEXT("&") : TEXT("?")) + TEXT("action=logout"));
    Request->SetVerb(TEXT("POST"));
    Request->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
    Request->SetContentAsString(Json);
    Request->SetTimeout(8.0f);
    Request->ProcessRequest();
}

void UMistLandGameInstance::CancelAccountRequest()
{
    if (AccountRequest.IsValid())
    {
        AccountRequest->OnProcessRequestComplete().Unbind();
        AccountRequest->CancelRequest();
        AccountRequest.Reset();
    }
}

void UMistLandGameInstance::SendAccountRequest(
    bool bRegistration, const TSharedRef<FJsonObject>& JsonBody,
    bool bRefresh)
{
    if (AccountRequest.IsValid() ||
        UpdateStatus != EMistLandUpdateStatus::UpToDate ||
        !GetWorld() ||
        UGameplayStatics::GetCurrentLevelName(GetWorld(), true) != TEXT("Entry"))
    {
        return;
    }

    auto SetFeedback = [this, bRegistration](const FString& Message)
    {
        TSharedPtr<STextBlock> Feedback = bRegistration ? RegisterFeedback : LoginFeedback;
        if (Feedback.IsValid())
        {
            Feedback->SetText(FText::FromString(Message));
        }
    };

    const FString ApiUrl = GetAccountApiUrl();
    if (ApiUrl.IsEmpty() || !AllowedUpdateEndpoint(ApiUrl))
    {
        SetFeedback(TEXT("API de contas nao configurada ou HTTPS obrigatorio."));
        return;
    }

    FString JsonText;
    TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&JsonText);
    if (!FJsonSerializer::Serialize(JsonBody, Writer))
    {
        SetFeedback(TEXT("Falha ao preparar formulario."));
        return;
    }

    TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request =
        FHttpModule::Get().CreateRequest();
    Request->SetURL(ApiUrl +
        (ApiUrl.Contains(TEXT("?")) ? TEXT("&") : TEXT("?")) +
        (bRefresh ? TEXT("action=refresh") :
            (bRegistration ? TEXT("action=register") : TEXT("action=login"))));
    Request->SetVerb(TEXT("POST"));
    Request->SetHeader(TEXT("Content-Type"), TEXT("application/json; charset=utf-8"));
    Request->SetHeader(TEXT("Accept"), TEXT("application/json"));
    Request->SetContentAsString(JsonText);
    Request->SetTimeout(15.0f);

    const TWeakObjectPtr<UMistLandGameInstance> WeakSelf(this);
    Request->OnProcessRequestComplete().BindLambda(
        [WeakSelf, bRegistration, bRefresh](FHttpRequestPtr Finished,
                                  FHttpResponsePtr Response, bool bSucceeded)
        {
            UMistLandGameInstance* Instance = WeakSelf.Get();
            if (!Instance ||
                Instance->BootPhase == EMistLandBootPhase::ShuttingDown)
            {
                return;
            }

            const int32 Code = Response.IsValid() ?
                Response->GetResponseCode() : 0;
            const FString Data = Response.IsValid() &&
                Response->GetContent().Num() <= 16384
                ? Response->GetContentAsString() : FString();
            Instance->AccountRequest.Reset();
            Instance->ProcessAccountResponse(bRegistration, bSucceeded, Code, Data, bRefresh);
        });

    AccountRequest = Request;
    if (!Request->ProcessRequest())
    {
        CancelAccountRequest();
        SetFeedback(TEXT("Nao foi possivel conectar a API de contas."));
    }
}

void UMistLandGameInstance::ProcessAccountResponse(
    bool bRegistration, bool bTransportOk,
    int32 HttpCode, const FString& JsonText, bool bRefresh)
{
    if (UpdateStatus != EMistLandUpdateStatus::UpToDate ||
        !GetWorld() ||
        UGameplayStatics::GetCurrentLevelName(GetWorld(), true) != TEXT("Entry"))
    {
        return;
    }

    TSharedPtr<STextBlock> Feedback = bRegistration ? RegisterFeedback : LoginFeedback;
    if (!Feedback.IsValid())
    {
        return;
    }

    if (!bTransportOk)
    {
        Feedback->SetText(FText::FromString(
            TEXT("Falha de conexao com o site. Verifique Apache/MySQL.")));
        return;
    }

    TSharedPtr<FJsonObject> Obj;
    const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
    if (!FJsonSerializer::Deserialize(Reader, Obj) || !Obj.IsValid())
    {
        Feedback->SetText(FText::FromString(
            TEXT("Resposta invalida da API de contas.")));
        return;
    }

    bool bOk = false;
    FString Code;
    if (!Obj->TryGetBoolField(TEXT("ok"), bOk) ||
        !Obj->TryGetStringField(TEXT("code"), Code))
    {
        Feedback->SetText(FText::FromString(
            TEXT("Resposta incompleta da API de contas.")));
        return;
    }

    if (bRegistration && HttpCode == 201 && bOk && Code == TEXT("registered"))
    {
        Feedback->SetText(FText::FromString(
            TEXT("Conta criada no banco! Volte para login para entrar.")));
        return;
    }

    if (!bRegistration && HttpCode == 200 && bOk &&
        Code == TEXT("authenticated"))
    {
        FString Username, Token, Scope;
        int32 Lifetime = 0;
        if (!Obj->TryGetStringField(TEXT("username"), Username) ||
            !Obj->TryGetStringField(TEXT("session_token"), Token) ||
            !Obj->TryGetStringField(TEXT("scope"), Scope) ||
            !Obj->TryGetNumberField(TEXT("expires_in_seconds"), Lifetime) ||
            Username.IsEmpty() || Token.Len() != 64 ||
            Scope != TEXT("web-account") || Lifetime <= 0)
        {
            Feedback->SetText(FText::FromString(
                TEXT("Resposta de autenticacao incompleta ou invalida.")));
            return;
        }

        auto IsHexToken = [](const FString& Value) -> bool
        {
            if (Value.Len() != 64) return false;
            for (const TCHAR Ch : Value)
            {
                if (!((Ch >= TEXT('0') && Ch <= TEXT('9')) ||
                      (Ch >= TEXT('a') && Ch <= TEXT('f')))) return false;
            }
            return true;
        };
        if (!IsHexToken(Token))
        {
            Feedback->SetText(FText::FromString(
                TEXT("Token de autenticacao invalido.")));
            return;
        }

        const bool bPersist = bRefresh || bRememberAccount;
        FString NewRefresh;
        if (bPersist)
        {
            int32 RefreshLifetime = 0;
            if (!Obj->TryGetStringField(TEXT("refresh_token"), NewRefresh) ||
                !Obj->TryGetNumberField(TEXT("refresh_expires_in_seconds"),
                    RefreshLifetime) ||
                !IsHexToken(NewRefresh) || RefreshLifetime <= 0)
            {
                Feedback->SetText(FText::FromString(
                    TEXT("API de contas nao forneceu credencial de renovacao valida.")));
                return;
            }
        }

        // The password is already cleared. Remember-me uses the Windows
        // Credential Manager, never a plaintext file or a saved password.
        const FString Url = GetAccountApiUrl();
        bool bRememberSaved = true;
        AutoLoginNotice.Empty();
        if (bPersist)
        {
            // Save + readback via WinCred, or via user-scoped Windows DPAPI
            // ciphertext if the credential API is unavailable.
            bRememberSaved = MistLandRememberMe::Save(Url, NewRefresh);
            if (!bRememberSaved)
            {
                AutoLoginNotice = TEXT(
                    "Login realizado, mas este Windows nao conseguiu salvar "
                    "a credencial automatica. Verifique o Gerenciador de Credenciais.");
                UE_LOG(LogTemp, Warning,
                    TEXT("MistLand AutoLogin: falha ao persistir credencial de renovacao."));
            }
            else
            {
                UE_LOG(LogTemp, Display,
                    TEXT("MistLand AutoLogin: credencial protegida e verificada para proxima inicializacao."));
            }
        }
        else
        {
            MistLandRememberMe::Forget(Url);
            UE_LOG(LogTemp, Display,
                TEXT("MistLand AutoLogin: manter conectado desativado; credencial removida."));
        }

        WebSessionToken = Token;
        WebAccountName = Username;
        if (bRefresh)
        {
            UE_LOG(LogTemp, Display,
                TEXT("MistLand AutoLogin: sessao restaurada automaticamente sem senha."));
        }
        Feedback->SetText(FText::FromString(
            bRememberSaved
                ? FString::Printf(TEXT("Conta %s autenticada no site."), *Username)
                : FString::Printf(TEXT("Conta %s autenticada. Nao foi possivel salvar login automatico."), *Username)));

        // Neither a web session nor a refresh token admits a character to
        // the world. The LoginServer authorization step remains mandatory.
#if !UE_BUILD_SHIPPING
        ShowCharacterSelectionPreview();
#endif
        return;
    }

    if (bRefresh && HttpCode == 401 && Code == TEXT("invalid_refresh"))
    {
        UE_LOG(LogTemp, Warning,
            TEXT("MistLand AutoLogin: credencial expirada ou revogada; retorno ao login manual."));
        MistLandRememberMe::Forget(GetAccountApiUrl());
        Feedback->SetText(FText::FromString(
            TEXT("A sessao salva expirou. Entre com sua senha uma vez para renovar.")));
        return;
    }

    FString Message = TEXT("Nao foi possivel concluir a solicitacao.");
    if (HttpCode == 401) Message = TEXT("Usuario ou senha incorretos.");
    else if (HttpCode == 409) Message = TEXT("Nao foi possivel cadastrar com esses dados.");
    else if (HttpCode == 422) Message = TEXT("Verifique os campos do formulario.");
    else if (HttpCode == 429) Message = TEXT("Muitas tentativas. Tente novamente em alguns minutos.");
    else if (HttpCode == 503 && Code == TEXT("auth_migration_required"))
        Message = TEXT("Banco de login automatico incompleto: importe sql/migrations/003_auth_refresh.sql no mistland_auth.");
    else if (HttpCode == 503 && Code == TEXT("auth_database_misconfigured"))
        Message = TEXT("API conectada ao banco errado. Use mistland_auth em accounts.local.php.");
    else if (HttpCode == 503 && Code == TEXT("database_not_configured"))
        Message = TEXT("Configure a conexao MySQL em api/mistland/accounts.local.php.");
    else if (HttpCode == 503)
        Message = TEXT("Servidor de contas indisponivel. Verifique MySQL e a configuracao PHP.");
    else if (HttpCode == 403) Message = TEXT("Conexao segura HTTPS necessaria.");
    else if (HttpCode == 404) Message = TEXT("API de contas nao encontrada no site.");
    Feedback->SetText(FText::FromString(Message));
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

    ClearAccountInputs();
    CharacterFrontEnd.Reset();
    PreviewAppearanceComponent.Reset();
#if !UE_BUILD_SHIPPING
    CancelCharacterRequest();
    ConfirmedCharacterIds.Reset();
#endif
    FrontEndWidget.Reset();
    FrontEndViewport.Reset();
    UpdateStatusWidget.Reset();
}

#if !UE_BUILD_SHIPPING
void UMistLandGameInstance::EnterWorldForDevelopment()
{
    UWorld* World = GetWorld();
    if (!bDevelopmentTravelQueued || !World ||
        World->GetNetMode() != NM_Standalone ||
        UGameplayStatics::GetCurrentLevelName(World, true) != TEXT("Entry") ||
        UpdateStatus != EMistLandUpdateStatus::UpToDate ||
        ActiveDevelopmentRoleId.IsEmpty() ||
        !ConfirmedCharacterIds.Contains(ActiveDevelopmentRoleId) ||
        WebSessionToken.IsEmpty())
    {
        UE_LOG(LogTemp, Warning,
            TEXT("MistLand Characters: viagem local cancelada; estado ou personagem invalido."));
        bDevelopmentTravelQueued = false;
        if (CharacterFrontEnd.IsValid())
        {
            CharacterFrontEnd->SetServiceStatus(
                TEXT("Nao foi possivel entrar. Recarregue a lista e selecione o personagem."));
        }
        return;
    }

    // Full asset package path avoids ambiguity of short map names in PIE.
    // Existing WorldGameMode/PlayerController spawn and control Manny.
    const FName Destination(TEXT("/Game/Maps/MistLand_World"));
    UE_LOG(LogTemp, Display,
        TEXT("MistLand Characters: role_id %s entrando no mundo DEV %s"),
        *ActiveDevelopmentRoleId, *Destination.ToString());

    bDevelopmentTravelQueued = false;
    HideFrontEnd();
    UGameplayStatics::OpenLevel(World, Destination, true);
}
#endif


void UMistLandGameInstance::SetUpdateStatus(
    EMistLandUpdateStatus NewStatus, const FString& Message)
{
    UpdateStatus = NewStatus;
    UpdateStatusMessage = Message;
    if (UpdateStatusWidget.IsValid())
    {
        UpdateStatusWidget->SetText(FText::FromString(UpdateStatusMessage));
    }
    UE_LOG(LogTemp, Display, TEXT("MistLand Update: %s"), *Message);

    if (NewStatus == EMistLandUpdateStatus::UpToDate)
    {
        ShowAccountFrontEnd();
    }
}

void UMistLandGameInstance::CancelUpdateCheck()
{
    if (UpdateRequest.IsValid())
    {
        UpdateRequest->OnProcessRequestComplete().Unbind();
        UpdateRequest->CancelRequest();
        UpdateRequest.Reset();
    }
}

void UMistLandGameInstance::BeginUpdateCheck()
{
    if (IsRunningDedicatedServer() ||
        !GetWorld() ||
        UGameplayStatics::GetCurrentLevelName(GetWorld(), true) != TEXT("Entry"))
    {
        return;
    }

    CancelUpdateCheck();

    FString ManifestUrl;
    if (GConfig)
    {
        GConfig->GetString(TEXT("MistLandUpdates"), TEXT("ManifestUrl"),
            ManifestUrl, GGameIni);
    }
    ManifestUrl.TrimStartAndEndInline();

#if !UE_BUILD_SHIPPING
    if (ManifestUrl.IsEmpty())
    {
        // The editor may have cached Game.ini before the Git Pull. This
        // localhost fallback is intentionally excluded from Shipping builds.
        ManifestUrl = TEXT("http://127.0.0.1/api/mistland/manifest.php");
        UE_LOG(LogTemp, Warning,
            TEXT("MistLand Update: ManifestUrl nao encontrada em '%s'. Usando API local de desenvolvimento: %s"),
            *GGameIni, *ManifestUrl);
    }
#endif
    if (ManifestUrl.IsEmpty())
    {
        SetUpdateStatus(EMistLandUpdateStatus::Failed,
            TEXT("Falha: URL de atualizacoes nao configurada."));
        return;
    }

    if (!AllowedUpdateEndpoint(ManifestUrl))
    {
        UE_LOG(LogTemp, Error, TEXT("MistLand Update: URL rejeitada: [%s]"), *ManifestUrl);
        SetUpdateStatus(EMistLandUpdateStatus::Failed,
            FString::Printf(TEXT("Falha: URL de atualizacao invalida ou vazia (%s)."), *ManifestUrl));
        return;
    }

    const FString Platform = GetMistLandPlatform();
    if (Platform.IsEmpty())
    {
        SetUpdateStatus(EMistLandUpdateStatus::Failed,
            TEXT("Falha: plataforma nao suportada no manifesto."));
        return;
    }

    FString LocalClientVersion;
    FString LocalContentVersion;
    ReadInstalledUpdateVersions(LocalClientVersion, LocalContentVersion);
    if (LocalClientVersion.IsEmpty() || LocalContentVersion.IsEmpty())
    {
        SetUpdateStatus(EMistLandUpdateStatus::Failed,
            TEXT("Falha: versao local nao configurada."));
        return;
    }

    TArray<int32> LocalSegments;
    if (!ParseClientVersion(LocalClientVersion, LocalSegments) ||
        LocalContentVersion.IsEmpty())
    {
        SetUpdateStatus(EMistLandUpdateStatus::Failed,
            TEXT("Falha: versao local invalida."));
        return;
    }

    SetUpdateStatus(EMistLandUpdateStatus::Checking,
        TEXT("Consultando versoes no site MistLand..."));

    TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request =
        FHttpModule::Get().CreateRequest();
    Request->SetURL(ManifestUrl +
        (ManifestUrl.Contains(TEXT("?")) ? TEXT("&") : TEXT("?")) +
        TEXT("platform=") + Platform);
    Request->SetVerb(TEXT("GET"));
    Request->SetHeader(TEXT("Accept"), TEXT("application/json"));
    Request->SetTimeout(15.0f);

    const TWeakObjectPtr<UMistLandGameInstance> WeakSelf(this);
    Request->OnProcessRequestComplete().BindLambda(
        [WeakSelf](FHttpRequestPtr CompletedRequest,
                   FHttpResponsePtr Response, bool bSucceeded)
        {
            UMistLandGameInstance* Instance = WeakSelf.Get();
            if (!Instance ||
                Instance->BootPhase == EMistLandBootPhase::ShuttingDown)
            {
                return;
            }

            const int32 Code = Response.IsValid() ?
                Response->GetResponseCode() : 0;
            const FString Body = Response.IsValid() &&
                Response->GetContent().Num() <= 65536
                ? Response->GetContentAsString() : FString();
            Instance->UpdateRequest.Reset();
            Instance->ProcessUpdateResponse(bSucceeded, Code, Body);
        });

    UpdateRequest = Request;
    if (!Request->ProcessRequest())
    {
        CancelUpdateCheck();
        SetUpdateStatus(EMistLandUpdateStatus::Failed,
            TEXT("Nao foi possivel iniciar a consulta ao site. Tente novamente."));
    }
}

void UMistLandGameInstance::ProcessUpdateResponse(
    bool bNetworkOk, int32 StatusCode, const FString& Json)
{
    if (!bNetworkOk || StatusCode != 200 || Json.IsEmpty())
    {
        SetUpdateStatus(EMistLandUpdateStatus::Failed,
            FString::Printf(TEXT("Falha na API de atualizacoes (HTTP %d)."), StatusCode));
        return;
    }

    TSharedPtr<FJsonObject> Manifest;
    const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Json);
    if (!FJsonSerializer::Deserialize(Reader, Manifest) || !Manifest.IsValid())
    {
        SetUpdateStatus(EMistLandUpdateStatus::Failed,
            TEXT("Falha: resposta JSON invalida do site."));
        return;
    }

    int32 Schema = 0;
    FString Service, Channel, Platform;
    FString Latest, Minimum, RemoteContent;
    const TArray<TSharedPtr<FJsonValue>>* Files = nullptr;
    if (!Manifest->TryGetNumberField(TEXT("schema"), Schema) ||
        Schema != 1 ||
        !Manifest->TryGetStringField(TEXT("service"), Service) ||
        Service != TEXT("mistland-updates") ||
        !Manifest->TryGetStringField(TEXT("channel"), Channel) ||
        !Manifest->TryGetStringField(TEXT("platform"), Platform) ||
        Platform != GetMistLandPlatform() ||
        !Manifest->TryGetStringField(TEXT("latest_client_version"), Latest) ||
        !Manifest->TryGetStringField(TEXT("minimum_client_version"), Minimum) ||
        !Manifest->TryGetStringField(TEXT("content_version"), RemoteContent) ||
        !Manifest->TryGetArrayField(TEXT("files"), Files) || !Files ||
        Channel.IsEmpty() || RemoteContent.IsEmpty())
    {
        SetUpdateStatus(EMistLandUpdateStatus::Failed,
            TEXT("Falha: manifesto de atualizacoes incompleto ou incompativel."));
        return;
    }

#if UE_BUILD_SHIPPING
    if (Channel != TEXT("production") && Channel != TEXT("stable"))
    {
        SetUpdateStatus(EMistLandUpdateStatus::Failed,
            TEXT("Falha: canal de atualizacao nao permitido na versao de producao."));
        return;
    }
#endif

    FString LocalClient, LocalContent;
    ReadInstalledUpdateVersions(LocalClient, LocalContent);

    TArray<int32> Installed, LatestParts, MinimumParts;
    if (!ParseClientVersion(LocalClient, Installed) ||
        !ParseClientVersion(Latest, LatestParts) ||
        !ParseClientVersion(Minimum, MinimumParts) ||
        CompareClientVersions(MinimumParts, LatestParts) > 0)
    {
        SetUpdateStatus(EMistLandUpdateStatus::Failed,
            TEXT("Falha: versoes invalidas publicadas pelo site."));
        return;
    }

    if (CompareClientVersions(Installed, MinimumParts) < 0 ||
        CompareClientVersions(Installed, LatestParts) < 0)
    {
        SetUpdateStatus(EMistLandUpdateStatus::UpdateRequired,
            FString::Printf(TEXT("Versao nova detectada: %s. Atualizacao do aplicativo pendente."),
                *Latest));
        return;
    }

    if (LocalContent != RemoteContent || Files->Num() > 0)
    {
        SetUpdateStatus(EMistLandUpdateStatus::UpdateRequired,
            TEXT("Atualizacao de recursos necessaria. Instalacao de pacotes ainda nao integrada."));
        return;
    }

    SetUpdateStatus(EMistLandUpdateStatus::UpToDate,
        FString::Printf(TEXT("Cliente %s e recursos %s atualizados. Login sera a proxima etapa."),
            *LocalClient, *LocalContent));
}
