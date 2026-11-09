#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "MistLandAppearanceTypes.h"
class FJsonObject;
class IHttpRequest;
class STextBlock;
class SEditableTextBox;
class SWidget;
class SMistLandCharacterFrontEnd;
class UGameViewportClient;
class UMistLandAppearanceComponent;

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

UENUM(BlueprintType)
enum class EMistLandUpdateStatus : uint8
{
    NotStarted,
    Checking,
    UpToDate,
    UpdateRequired,
    Failed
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

    UFUNCTION(BlueprintPure, Category = "MistLand|Updates")
    EMistLandUpdateStatus GetUpdateStatus() const { return UpdateStatus; }

    UFUNCTION(BlueprintPure, Category = "MistLand|Updates")
    FString GetUpdateStatusMessage() const { return UpdateStatusMessage; }

    /** Web identity only; cannot grant access to a WorldServer. */
    UFUNCTION(BlueprintPure, Category = "MistLand|Account")
    bool HasWebAccountSession() const { return !WebSessionToken.IsEmpty(); }

    UFUNCTION(BlueprintPure, Category = "MistLand|Account")
    FString GetWebAccountName() const { return WebAccountName; }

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
    TSharedPtr<SMistLandCharacterFrontEnd> CharacterFrontEnd;
    TWeakObjectPtr<UMistLandAppearanceComponent> PreviewAppearanceComponent;
    TWeakObjectPtr<UGameViewportClient> FrontEndViewport;
    TSharedPtr<STextBlock> UpdateStatusWidget;
    // Transient frontend fields; never cache or log a password.
    TSharedPtr<SEditableTextBox> LoginAccountInput;
    TSharedPtr<SEditableTextBox> LoginPasswordInput;
    TSharedPtr<STextBlock> LoginFeedback;
    TSharedPtr<SEditableTextBox> RegisterAccountInput;
    TSharedPtr<SEditableTextBox> RegisterEmailInput;
    TSharedPtr<SEditableTextBox> RegisterPasswordInput;
    TSharedPtr<SEditableTextBox> RegisterPasswordConfirmInput;
    TSharedPtr<STextBlock> RegisterFeedback;
    TSharedPtr<IHttpRequest, ESPMode::ThreadSafe> UpdateRequest;
    TSharedPtr<IHttpRequest, ESPMode::ThreadSafe> AccountRequest;

    // Never serialized or printed. Token is valid only for web identity;
    // the native LoginServer still needs an authenticated session handoff.
    FString WebSessionToken;
    FString WebAccountName;
    // Retained across Slate screen replacement so storage failures cannot
    // vanish behind the character selection screen.
    FString AutoLoginNotice;
#if !UE_BUILD_SHIPPING
    TSharedPtr<IHttpRequest, ESPMode::ThreadSafe> CharacterRequest;
    TSet<FString> ConfirmedCharacterIds;
    enum class ECharacterRequestKind : uint8 { List, Create, Select };
    FString PendingDevelopmentRoleId;
    FString ActiveDevelopmentRoleId;
    FString ActiveDevelopmentCharacterName;
    int32 ActiveDevelopmentCharacterLevel = 0;
    bool bDevelopmentTravelQueued = false;
#endif
    // Enabled by default on Windows; user can uncheck it in Login.
    bool bRememberAccount = !!PLATFORM_WINDOWS;

    UPROPERTY(Transient)
    EMistLandUpdateStatus UpdateStatus = EMistLandUpdateStatus::NotStarted;

    UPROPERTY(Transient)
    FString UpdateStatusMessage = TEXT("Aguardando verificacao de atualizacoes.");

    void RefreshFrontEndForWorld(UWorld* World);
    void ShowFrontEnd();
    void ShowAccountFrontEnd();
    void ShowLoginPage();
    void LogoutWebAccount();
    void TryAutoLogin();
    FString GetAccountApiUrl() const;
#if !UE_BUILD_SHIPPING
    void ShowCharacterSelectionPreview();
    void HandleAppearanceEdited(const FMistLandAppearanceProfile& Edited);
    void RequestCharacterList();
    void CreateTestCharacter(int32 Slot, const FString& Name,
                             int32 ClassId, int32 BodyType);
    void EnterSelectedTestWorld(const FString& RoleId);
    void SendCharacterRequest(ECharacterRequestKind Kind,
                              const TSharedRef<FJsonObject>& Body);
    void ProcessCharacterResponse(ECharacterRequestKind Kind, bool bTransportOk,
                                  int32 HttpCode, const FString& Body);
    void CancelCharacterRequest();
    FString GetCharacterApiUrl() const;
#endif
    void ShowRegistrationPage();
    void ReplaceFrontEndScreen(const TSharedRef<SWidget>& Screen);
    TSharedRef<SWidget> BuildLoginPage();
    TSharedRef<SWidget> BuildRegistrationPage();
    void SubmitLoginForm();
    void SubmitRegistrationForm();
    void ClearAccountInputs();
    void SendAccountRequest(bool bRegistration,
                            const TSharedRef<FJsonObject>& JsonBody,
                            bool bRefresh = false);
    void ProcessAccountResponse(bool bRegistration, bool bTransportOk,
                                int32 HttpCode, const FString& JsonText,
                                bool bRefresh = false);
    void CancelAccountRequest();
    void HideFrontEnd();
    void BeginUpdateCheck();
    void CancelUpdateCheck();
    void ProcessUpdateResponse(bool bNetworkOk, int32 StatusCode, const FString& Json);
    void SetUpdateStatus(EMistLandUpdateStatus NewStatus, const FString& Message);
#if !UE_BUILD_SHIPPING
    void EnterWorldForDevelopment();
#endif

    void SetBootPhase(EMistLandBootPhase NewPhase);
    void HandlePreLoadMap(const FString& InMapName);
    void HandlePostLoadMap(UWorld* LoadedWorld);
};
