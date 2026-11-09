#pragma once

#include "CoreMinimal.h"
#include "MistLandAppearanceTypes.h"
#include "Widgets/SCompoundWidget.h"

class SBox;
class SEditableTextBox;
class STextBlock;

DECLARE_DELEGATE_OneParam(FMistLandAppearanceEdited, const FMistLandAppearanceProfile&);
DECLARE_DELEGATE_FourParams(FMistLandCreateCharacterRequested, int32,
                            const FString&, int32, int32);
DECLARE_DELEGATE_OneParam(FMistLandEnterTestWorldRequested, const FString&);
DECLARE_DELEGATE(FMistLandRefreshCharacterListRequested);

struct FMistLandCharacterEntry
{
    FString RoleId;
    FString Name;
    int32 Slot = 0;
    int32 ClassId = 0;
    int32 BodyType = 1;
    int32 Level = 1;
};

/**
 * Native Unreal UI built from the MistLand reference images.
 * No fictitious character list, VIP entitlement, or create request is sent.
 * Avatar/cinema scenery is a separate 3D-content integration.
 */
class SMistLandCharacterFrontEnd final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SMistLandCharacterFrontEnd) {}
        SLATE_ARGUMENT(FString, AccountName)
        SLATE_EVENT(FSimpleDelegate, OnReturnToLogin)
        SLATE_EVENT(FMistLandAppearanceEdited, OnAppearanceEdited)
        SLATE_EVENT(FMistLandCreateCharacterRequested, OnCreateCharacter)
        SLATE_EVENT(FMistLandEnterTestWorldRequested, OnEnterTestWorld)
        SLATE_EVENT(FMistLandRefreshCharacterListRequested, OnRefreshCharacterList)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);

    /** Real, authenticated list from the game database, not placeholders. */
    void SetCharacters(const TArray<FMistLandCharacterEntry>& InCharacters,
                       int32 InUnlockedVipSlots);
    void SetServiceStatus(const FString& Status);
    void ShowSelectionAfterCreate();

private:
    FString AccountName;
    FSimpleDelegate ReturnToLogin;
    FMistLandAppearanceEdited AppearanceEdited;
    FMistLandCreateCharacterRequested CreateCharacterRequested;
    FMistLandEnterTestWorldRequested EnterTestWorldRequested;
    FMistLandRefreshCharacterListRequested RefreshCharacterListRequested;
    TArray<FMistLandCharacterEntry> Characters;
    int32 VipSlotsUnlocked = 0;
    int32 PendingCreateSlot = 0;
    FString SelectedRoleId;
    FString ServiceStatus = TEXT("Carregando personagens do banco do jogo...");
    bool bCharacterListLoaded = false;
    FMistLandAppearanceProfile Appearance;
    TSharedPtr<SBox> ScreenRoot;
    TSharedPtr<SBox> SettingsRoot;
    TSharedPtr<SEditableTextBox> CharacterNameInput;
    TSharedPtr<STextBlock> FeedbackText;
    int32 SelectedClass = 0;
    int32 SelectedBody = 1;
    int32 ActiveCategory = 0;
    TMap<FString, float> Sliders;
    TMap<int32, int32> SelectedPresets;
    int32 SkinColorIndex = 0;
    int32 HairColorIndex = 0;

    void OpenSelection();
    void OpenCreation();
    void RefreshSettings();
    TSharedRef<SWidget> BuildSelection();
    TSharedRef<SWidget> BuildCreation(); // C44 MetaHuman UI retained, paused
    TSharedRef<SWidget> BuildTestCreation(); // Manny temporary gameplay
    TSharedRef<SWidget> BuildSettings();
    TSharedRef<SWidget> MakeSlider(const FString& Key, const FString& Label);
    TSharedRef<SWidget> MakePresets(const FString& Title, int32 Count);
    TSharedRef<SWidget> MakePalette(bool bSkin);
    void SubmitCharacterPreview();
    void EmitAppearanceEdited();
};
