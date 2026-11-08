#pragma once

#include "CoreMinimal.h"
#include "MistLandAppearanceTypes.h"
#include "Widgets/SCompoundWidget.h"

class SBox;
class SEditableTextBox;
class STextBlock;

DECLARE_DELEGATE_OneParam(FMistLandAppearanceEdited, const FMistLandAppearanceProfile&);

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
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);

private:
    FString AccountName;
    FSimpleDelegate ReturnToLogin;
    FMistLandAppearanceEdited AppearanceEdited;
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
    TSharedRef<SWidget> BuildCreation();
    TSharedRef<SWidget> BuildSettings();
    TSharedRef<SWidget> MakeSlider(const FString& Key, const FString& Label);
    TSharedRef<SWidget> MakePresets(const FString& Title, int32 Count);
    TSharedRef<SWidget> MakePalette(bool bSkin);
    void SubmitCharacterPreview();
    void EmitAppearanceEdited();
};
