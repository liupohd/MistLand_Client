#include "SMistLandCharacterFrontEnd.h"

#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
const FLinearColor Gold(0.94f, 0.74f, 0.43f, 1.0f);
const FLinearColor Muted(0.76f, 0.71f, 0.81f, 1.0f);
const FLinearColor Frame(0.10f, 0.040f, 0.15f, 0.88f);
const FLinearColor Active(0.39f, 0.17f, 0.42f, 1.0f);
const FLinearColor Inactive(0.095f, 0.045f, 0.13f, 0.93f);
const TCHAR* const Classes[] = {
    TEXT("Guerreiro"), TEXT("Mago"), TEXT("Arqueiro"),
    TEXT("Monge"), TEXT("Assassino")
};
const TCHAR* const Categories[] = {
    TEXT("Rosto"), TEXT("Cabelo"), TEXT("Olhos"),
    TEXT("Sobrancelhas"), TEXT("Marcas"), TEXT("Corpo"),
    TEXT("Trajes"), TEXT("Acessorios")
};
constexpr int32 FreeSlots = 4;
constexpr int32 VipSlots = 3;
static_assert(FreeSlots + VipSlots == 7, "MistLand slot policy");

TSharedRef<SWidget> CenterPreviewNotice(const FString& Message)
{
    // Transparent center: the actual game scene and 3D preview actor render
    // behind this overlay once added to the Entry map in Unreal Editor.
    return SNew(SBox)
        .HAlign(HAlign_Center)
        .VAlign(VAlign_Bottom)
        .Padding(FMargin(8.0f, 0.0f, 8.0f, 42.0f))
        [
            SNew(SBorder)
            .BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
            .BorderBackgroundColor(FLinearColor(0.06f, 0.025f, 0.08f, 0.75f))
            .Padding(FMargin(14.0f, 7.0f))
            [
                SNew(STextBlock)
                .Text(FText::FromString(Message))
                .ColorAndOpacity(FSlateColor(Muted))
                .AutoWrapText(true)
            ]
        ];
}

TSharedRef<SWidget> Panel(const TSharedRef<SWidget>& Widget)
{
    return SNew(SBorder)
        .BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
        .BorderBackgroundColor(Frame)
        .Padding(FMargin(18.0f, 18.0f))
        [
            Widget
        ];
}
}

void SMistLandCharacterFrontEnd::Construct(const FArguments& InArgs)
{
    AccountName = InArgs._AccountName;
    ReturnToLogin = InArgs._OnReturnToLogin;
    AppearanceEdited = InArgs._OnAppearanceEdited;
    CreateCharacterRequested = InArgs._OnCreateCharacter;
    EnterTestWorldRequested = InArgs._OnEnterTestWorld;
    RefreshCharacterListRequested = InArgs._OnRefreshCharacterList;
    Appearance.BaseBodyId = FName(TEXT("Auriel_Female"));
    Appearance.FacePresetId = FName(TEXT("Face_01"));
    Appearance.BodyPresetId = FName(TEXT("Body_01"));

    ChildSlot
    [
        SAssignNew(ScreenRoot, SBox)
    ];
    OpenSelection();
}

void SMistLandCharacterFrontEnd::OpenSelection()
{
    CharacterNameInput.Reset();
    FeedbackText.Reset();
    SettingsRoot.Reset();
    ScreenRoot->SetContent(BuildSelection());
}

void SMistLandCharacterFrontEnd::OpenCreation()
{
    CharacterNameInput.Reset();
    FeedbackText.Reset();
    SettingsRoot.Reset();
    // MetaHuman creation remains saved in BuildCreation(), but is paused.
    // The temporary mannequin workflow only needs class, body and name.
    ScreenRoot->SetContent(BuildTestCreation());
}

void SMistLandCharacterFrontEnd::SetCharacters(
    const TArray<FMistLandCharacterEntry>& InCharacters, int32 InUnlockedVipSlots)
{
    Characters = InCharacters;
    VipSlotsUnlocked = FMath::Clamp(InUnlockedVipSlots, 0, 3);
    bCharacterListLoaded = true;
    ServiceStatus = TEXT("Personagens carregados do banco do jogo.");

    // Never keep a selected role when it is not in the authenticated list.
    bool bFound = false;
    for (const FMistLandCharacterEntry& Character : Characters)
    {
        if (Character.RoleId == SelectedRoleId)
        {
            bFound = true;
            break;
        }
    }
    if (!bFound)
    {
        SelectedRoleId = Characters.Num() > 0 ? Characters[0].RoleId : FString();
    }

    if (Characters.IsEmpty())
    {
        PendingCreateSlot = 0;
        OpenCreation();
    }
    else
    {
        OpenSelection();
    }
}

void SMistLandCharacterFrontEnd::ShowSelectionAfterCreate()
{
    OpenSelection();
}

void SMistLandCharacterFrontEnd::SetServiceStatus(const FString& Status)
{
    ServiceStatus = Status;
    if (FeedbackText.IsValid())
    {
        FeedbackText->SetText(FText::FromString(ServiceStatus));
    }
}

TSharedRef<SWidget> SMistLandCharacterFrontEnd::BuildSelection()
{
    const FMistLandCharacterEntry* Selected = nullptr;
    for (const FMistLandCharacterEntry& Character : Characters)
    {
        if (Character.RoleId == SelectedRoleId)
        {
            Selected = &Character;
            break;
        }
    }

    TSharedRef<SVerticalBox> Slots = SNew(SVerticalBox);
    Slots->AddSlot().AutoHeight().Padding(0, 0, 0, 18)
    [
        SNew(STextBlock)
        .Text(FText::FromString(TEXT("SELECIONAR PERSONAGEM")))
        .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 18))
        .ColorAndOpacity(FSlateColor(Gold))
    ];

    for (int32 Index = 0; Index < FreeSlots + VipSlots; ++Index)
    {
        const bool bVip = Index >= FreeSlots;
        const bool bLocked = bVip && Index >= FreeSlots + VipSlotsUnlocked;
        const FMistLandCharacterEntry* Occupied = nullptr;
        for (const FMistLandCharacterEntry& Character : Characters)
        {
            if (Character.Slot == Index)
            {
                Occupied = &Character;
                break;
            }
        }
        const FString RoleId = Occupied ? Occupied->RoleId : FString();
        const FString RowName = Occupied
            ? FString::Printf(TEXT("%02d  %s | Nv. %d | %s"),
                Index + 1, *Occupied->Name, Occupied->Level,
                Classes[FMath::Clamp(Occupied->ClassId, 0, 4)])
            : bLocked
                ? FString::Printf(TEXT("%02d  VIP BLOQUEADO"), Index + 1)
                : FString::Printf(
                bCharacterListLoaded
                    ? TEXT("%02d  + CRIAR PERSONAGEM")
                    : TEXT("%02d  + CRIAR (AGUARDANDO BANCO)"),
                Index + 1);
        const bool bSelected = !RoleId.IsEmpty() && RoleId == SelectedRoleId;

        Slots->AddSlot().AutoHeight().Padding(0, 0, 0, 8)
        [
            SNew(SButton)
            .Text(FText::FromString(RowName))
            .ContentPadding(FMargin(15.0f, 13.0f))
            .ButtonColorAndOpacity(bSelected ? Active : Inactive)
            // Opening a creation form is safe without the list; the database
            // still decides atomically whether the requested slot is free.
            .IsEnabled(!bLocked)
            .OnClicked_Lambda([this, Index, RoleId]()
            {
                if (!RoleId.IsEmpty())
                {
                    SelectedRoleId = RoleId;
                    OpenSelection();
                }
                else
                {
                    PendingCreateSlot = Index;
                    OpenCreation();
                }
                return FReply::Handled();
            })
        ];
    }

    Slots->AddSlot().AutoHeight().Padding(0, 13, 0, 9)
    [
        SNew(STextBlock)
        .Text(FText::FromString(TEXT("4 slots gratuitos + 3 VIP")))
        .ColorAndOpacity(FSlateColor(Gold))
    ];
    Slots->AddSlot().AutoHeight()
    [
        SNew(STextBlock)
        .Text(FText::FromString(FString::Printf(
            TEXT("VIP desbloqueados no servidor: %d / 3"), VipSlotsUnlocked)))
        .AutoWrapText(true)
        .ColorAndOpacity(FSlateColor(Muted))
    ];

    TSharedRef<SVerticalBox> Details = SNew(SVerticalBox);
    Details->AddSlot().AutoHeight().Padding(0, 0, 0, 18)
    [
        SNew(STextBlock)
        .Text(FText::FromString(TEXT("PERSONAGEM SELECIONADO")))
        .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 18))
        .ColorAndOpacity(FSlateColor(Gold))
    ];
    Details->AddSlot().AutoHeight().Padding(0, 0, 0, 13)
    [
        SNew(STextBlock)
        .Text(FText::FromString(Selected
            ? FString::Printf(TEXT("%s  |  Nivel %d  |  %s"),
                *Selected->Name, Selected->Level,
                Classes[FMath::Clamp(Selected->ClassId, 0, 4)])
            : TEXT("Nenhum personagem selecionado.")))
        .AutoWrapText(true)
        .ColorAndOpacity(FSlateColor(Muted))
    ];
    Details->AddSlot().AutoHeight().Padding(0, 0, 0, 15)
    [
        SAssignNew(FeedbackText, STextBlock)
        .Text(FText::FromString(ServiceStatus))
        .AutoWrapText(true)
        .ColorAndOpacity(FSlateColor(Gold))
    ];
#if !UE_BUILD_SHIPPING
    Details->AddSlot().AutoHeight().Padding(0, 0, 0, 10)
    [
        SNew(SButton)
        .Text(FText::FromString(TEXT("ENTRAR COM MANNY (DESENVOLVIMENTO)")))
        .HAlign(HAlign_Center)
        .ContentPadding(FMargin(13.0f, 12.0f))
        .IsEnabled(!SelectedRoleId.IsEmpty() && bCharacterListLoaded)
        .ButtonColorAndOpacity(Active)
        .OnClicked_Lambda([this]()
        {
            if (!SelectedRoleId.IsEmpty())
            {
                EnterTestWorldRequested.ExecuteIfBound(SelectedRoleId);
            }
            return FReply::Handled();
        })
    ];
#endif
    Details->AddSlot().AutoHeight().Padding(0, 0, 0, 10)
    [
        SNew(SButton)
        .Text(FText::FromString(TEXT("RECARREGAR PERSONAGENS")))
        .HAlign(HAlign_Center)
        .ContentPadding(FMargin(13.0f, 10.0f))
        .OnClicked_Lambda([this]()
        {
            SetServiceStatus(TEXT("Consultando personagens novamente..."));
            RefreshCharacterListRequested.ExecuteIfBound();
            return FReply::Handled();
        })
    ];
    Details->AddSlot().AutoHeight().Padding(0, 0, 0, 10)
    [
        SNew(SButton)
        .Text(FText::FromString(TEXT("CRIAR OUTRO PERSONAGEM")))
        .HAlign(HAlign_Center)
        .ContentPadding(FMargin(13.0f, 10.0f))
        .IsEnabled(true)
        .OnClicked_Lambda([this]()
        {
            if (!bCharacterListLoaded)
            {
                PendingCreateSlot = 0;
                OpenCreation();
                SetServiceStatus(TEXT("Nao foi possivel verificar os slots. O servidor validara a criacao."));
                return FReply::Handled();
            }
            for (int32 Index = 0; Index < FreeSlots + VipSlotsUnlocked; ++Index)
            {
                bool bOccupied = false;
                for (const FMistLandCharacterEntry& Character : Characters)
                {
                    if (Character.Slot == Index) bOccupied = true;
                }
                if (!bOccupied)
                {
                    PendingCreateSlot = Index;
                    OpenCreation();
                    return FReply::Handled();
                }
            }
            SetServiceStatus(TEXT("Todos os seus slots disponiveis estao ocupados."));
            return FReply::Handled();
        })
    ];
    Details->AddSlot().AutoHeight()
    [
        SNew(SButton)
        .Text(FText::FromString(TEXT("SAIR / TROCAR CONTA")))
        .HAlign(HAlign_Center)
        .ContentPadding(FMargin(13.0f, 10.0f))
        .OnClicked_Lambda([this]()
        {
            ReturnToLogin.ExecuteIfBound();
            return FReply::Handled();
        })
    ];

    return SNew(SBorder)
        .BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
        .BorderBackgroundColor(FLinearColor(0.04f, 0.015f, 0.07f, 0.28f))
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().Padding(28, 18, 28, 12)
            [
                SNew(STextBlock)
                .Text(FText::FromString(TEXT("MISTLAND")))
                .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 42))
                .ColorAndOpacity(FSlateColor(Gold))
            ]
            + SVerticalBox::Slot().FillHeight(1).Padding(28, 0, 28, 24)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top)
                [
                    SNew(SBox).WidthOverride(405.0f)[Panel(Slots)]
                ]
                + SHorizontalBox::Slot().FillWidth(1)
                [
                    CenterPreviewNotice(
                        TEXT("Personagem jogavel: Manny provisoriamente"))
                ]
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top)
                [
                    SNew(SBox).WidthOverride(365.0f)[Panel(Details)]
                ]
            ]
        ];
}

TSharedRef<SWidget> SMistLandCharacterFrontEnd::BuildTestCreation()
{
    TSharedRef<SVerticalBox> Choices = SNew(SVerticalBox);
    Choices->AddSlot().AutoHeight().Padding(0, 0, 0, 13)
    [
        SNew(STextBlock)
        .Text(FText::FromString(TEXT("CLASSE")))
        .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 18))
        .ColorAndOpacity(FSlateColor(Gold))
    ];
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(Classes); ++Index)
    {
        Choices->AddSlot().AutoHeight().Padding(0, 0, 0, 8)
        [
            SNew(SButton)
            .Text(FText::FromString(Classes[Index]))
            .HAlign(HAlign_Center)
            .ButtonColorAndOpacity_Lambda([this, Index]()
            {
                return SelectedClass == Index ? Active : Inactive;
            })
            .OnClicked_Lambda([this, Index]()
            {
                SelectedClass = Index;
                return FReply::Handled();
            })
        ];
    }
    Choices->AddSlot().AutoHeight().Padding(0, 18, 0, 8)
    [
        SNew(STextBlock)
        .Text(FText::FromString(TEXT("CORPO")))
        .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 17))
        .ColorAndOpacity(FSlateColor(Gold))
    ];
    for (int32 Index = 0; Index < 2; ++Index)
    {
        Choices->AddSlot().AutoHeight().Padding(0, 0, 0, 8)
        [
            SNew(SButton)
            .Text(FText::FromString(Index == 0
                ? TEXT("Masculino") : TEXT("Feminino")))
            .HAlign(HAlign_Center)
            .ButtonColorAndOpacity_Lambda([this, Index]()
            {
                return SelectedBody == Index ? Active : Inactive;
            })
            .OnClicked_Lambda([this, Index]()
            {
                SelectedBody = Index;
                return FReply::Handled();
            })
        ];
    }

    TSharedRef<SVerticalBox> Form = SNew(SVerticalBox);
    Form->AddSlot().AutoHeight().Padding(0, 0, 0, 17)
    [
        SNew(STextBlock)
        .Text(FText::FromString(TEXT("CRIAR PERSONAGEM DE TESTE")))
        .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 20))
        .ColorAndOpacity(FSlateColor(Gold))
    ];
    Form->AddSlot().AutoHeight().Padding(0, 0, 0, 11)
    [
        SNew(STextBlock)
        .Text(FText::FromString(FString::Printf(
            TEXT("Slot %d | Manny | MetaHuman pausado"), PendingCreateSlot + 1)))
        .ColorAndOpacity(FSlateColor(Muted))
    ];
    Form->AddSlot().AutoHeight().Padding(0, 0, 0, 7)
    [
        SNew(STextBlock)
        .Text(FText::FromString(TEXT("NOME DO PERSONAGEM")))
        .ColorAndOpacity(FSlateColor(Gold))
    ];
    Form->AddSlot().AutoHeight().Padding(0, 0, 0, 14)
    [
        SAssignNew(CharacterNameInput, SEditableTextBox)
        .HintText(FText::FromString(TEXT("HeroiTeste")))
    ];
    Form->AddSlot().AutoHeight().Padding(0, 0, 0, 12)
    [
        SNew(SButton)
        .Text(FText::FromString(TEXT("CRIAR NO BANCO DO JOGO")))
        .HAlign(HAlign_Center)
        .ContentPadding(FMargin(18.0f, 12.0f))
        .ButtonColorAndOpacity(Active)
        .OnClicked_Lambda([this]()
        {
            SubmitCharacterPreview();
            return FReply::Handled();
        })
    ];
    Form->AddSlot().AutoHeight().Padding(0, 0, 0, 14)
    [
        SAssignNew(FeedbackText, STextBlock)
        .Text(FText::FromString(ServiceStatus))
        .AutoWrapText(true)
        .ColorAndOpacity(FSlateColor(Muted))
    ];
    Form->AddSlot().AutoHeight()
    [
        SNew(SButton)
        .Text(FText::FromString(TEXT("VOLTAR A SELECAO")))
        .HAlign(HAlign_Center)
        .OnClicked_Lambda([this]()
        {
            OpenSelection();
            return FReply::Handled();
        })
    ];

    return SNew(SBorder)
        .BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
        .BorderBackgroundColor(FLinearColor(0.04f, 0.015f, 0.07f, 0.28f))
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().Padding(28, 18, 28, 12)
            [
                SNew(STextBlock)
                .Text(FText::FromString(TEXT("MISTLAND")))
                .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 42))
                .ColorAndOpacity(FSlateColor(Gold))
            ]
            + SVerticalBox::Slot().FillHeight(1).Padding(28, 0, 28, 24)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top)
                [
                    SNew(SBox).WidthOverride(265.0f)[Panel(Choices)]
                ]
                + SHorizontalBox::Slot().FillWidth(1)
                [
                    CenterPreviewNotice(TEXT("Manny em desenvolvimento"))
                ]
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top)
                [
                    SNew(SBox).WidthOverride(385.0f)[Panel(Form)]
                ]
            ]
        ];
}

TSharedRef<SWidget> SMistLandCharacterFrontEnd::BuildCreation()
{
    TSharedRef<SVerticalBox> Choices = SNew(SVerticalBox);
    Choices->AddSlot().AutoHeight().Padding(0, 0, 0, 11)
    [
        SNew(STextBlock)
        .Text(FText::FromString(TEXT("CLASSE")))
        .ColorAndOpacity(FSlateColor(Gold))
        .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 17))
    ];

    for (int32 Index = 0; Index < UE_ARRAY_COUNT(Classes); ++Index)
    {
        Choices->AddSlot().AutoHeight().Padding(0, 0, 0, 7)
        [
            SNew(SButton)
            .Text(FText::FromString(Classes[Index]))
            .HAlign(HAlign_Center)
            .ContentPadding(FMargin(17.0f, 9.0f))
            .ButtonColorAndOpacity_Lambda([this, Index]()
            {
                return SelectedClass == Index ? Active : Inactive;
            })
            .OnClicked_Lambda([this, Index]()
            {
                SelectedClass = Index;
                // ClassId is gameplay metadata, not an anatomical morph.
                EmitAppearanceEdited();
                return FReply::Handled();
            })
        ];
    }

    Choices->AddSlot().AutoHeight().Padding(0, 22, 0, 12)
    [
        SNew(STextBlock)
        .Text(FText::FromString(TEXT("SEXO / CORPO")))
        .ColorAndOpacity(FSlateColor(Gold))
        .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 17))
    ];

    for (int32 Index = 0; Index < 2; ++Index)
    {
        Choices->AddSlot().AutoHeight().Padding(0, 0, 0, 7)
        [
            SNew(SButton)
            .Text(FText::FromString(Index == 0 ? TEXT("Masculino") : TEXT("Feminino")))
            .HAlign(HAlign_Center)
            .ContentPadding(FMargin(17.0f, 10.0f))
            .ButtonColorAndOpacity_Lambda([this, Index]()
            {
                return SelectedBody == Index ? Active : Inactive;
            })
            .OnClicked_Lambda([this, Index]()
            {
                SelectedBody = Index;
                Appearance.BaseBodyId = FName(Index == 0 ? TEXT("Auriel_Male") : TEXT("Auriel_Female"));
                EmitAppearanceEdited();
                return FReply::Handled();
            })
        ];
    }

    TSharedRef<SVerticalBox> CategoryMenu = SNew(SVerticalBox);
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(Categories); ++Index)
    {
        CategoryMenu->AddSlot().AutoHeight().Padding(0, 0, 0, 7)
        [
            SNew(SButton)
            .Text(FText::FromString(Categories[Index]))
            .ContentPadding(FMargin(7.0f, 10.0f))
            .ButtonColorAndOpacity_Lambda([this, Index]()
            {
                return ActiveCategory == Index ? Active : Inactive;
            })
            .OnClicked_Lambda([this, Index]()
            {
                ActiveCategory = Index;
                RefreshSettings();
                return FReply::Handled();
            })
        ];
    }

    TSharedRef<SVerticalBox> Right = SNew(SVerticalBox);
    Right->AddSlot().AutoHeight().Padding(0, 0, 0, 16)
    [
        SNew(STextBlock)
        .Text(FText::FromString(TEXT("PERSONALIZACAO")))
        .ColorAndOpacity(FSlateColor(Gold))
        .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 21))
    ];
    Right->AddSlot().FillHeight(1)
    [
        SNew(SHorizontalBox)
        + SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 14, 0)
        [
            SNew(SBox).WidthOverride(133.0f)[CategoryMenu]
        ]
        + SHorizontalBox::Slot().FillWidth(1)
        [
            SNew(SScrollBox)
            + SScrollBox::Slot()
            [
                SAssignNew(SettingsRoot, SBox)
            ]
        ]
    ];
    Right->AddSlot().AutoHeight().Padding(0, 18, 0, 5)
    [
        SNew(STextBlock)
        .Text(FText::FromString(TEXT("NOME DO PERSONAGEM")))
        .ColorAndOpacity(FSlateColor(Gold))
    ];
    Right->AddSlot().AutoHeight().Padding(0, 0, 0, 11)
    [
        SAssignNew(CharacterNameInput, SEditableTextBox)
        .HintText(FText::FromString(TEXT("Escolha o nome")))
    ];
    Right->AddSlot().AutoHeight().Padding(0, 0, 0, 10)
    [
        SNew(SButton)
        .Text(FText::FromString(TEXT("CRIAR PERSONAGEM")))
        .HAlign(HAlign_Center)
        .ContentPadding(FMargin(18.0f, 13.0f))
        .ButtonColorAndOpacity(Active)
        .OnClicked_Lambda([this]()
        {
            SubmitCharacterPreview();
            return FReply::Handled();
        })
    ];
    Right->AddSlot().AutoHeight().Padding(0, 0, 0, 8)
    [
        SAssignNew(FeedbackText, STextBlock)
        .Text(FText::FromString(TEXT("Previa editavel. Criacao real requer servidor.")))
        .AutoWrapText(true)
        .ColorAndOpacity(FSlateColor(Muted))
    ];
    Right->AddSlot().AutoHeight()
    [
        SNew(SButton)
        .Text(FText::FromString(TEXT("VOLTAR PARA PERSONAGENS")))
        .HAlign(HAlign_Center)
        .ContentPadding(FMargin(15.0f, 9.0f))
        .OnClicked_Lambda([this]()
        {
            OpenSelection();
            return FReply::Handled();
        })
    ];

    return SNew(SBorder)
        .BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
        .BorderBackgroundColor(FLinearColor(0.04f, 0.015f, 0.07f, 0.28f))
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().Padding(28, 18, 28, 12)
            [
                SNew(STextBlock)
                .Text(FText::FromString(TEXT("MISTLAND")))
                .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 42))
                .ColorAndOpacity(FSlateColor(Gold))
            ]
            + SVerticalBox::Slot().FillHeight(1).Padding(28, 0, 28, 24)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top)
                [
                    SNew(SBox).WidthOverride(240.0f)[Panel(Choices)]
                ]
                + SHorizontalBox::Slot().FillWidth(1)
                [
                    CenterPreviewNotice(
                        TEXT("O avatar 3D usara morph targets e assets da Unreal"))
                ]
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Fill)
                [
                    SNew(SBox).WidthOverride(475.0f)[Panel(Right)]
                ]
            ]
        ];
}

void SMistLandCharacterFrontEnd::RefreshSettings()
{
    if (SettingsRoot.IsValid())
    {
        SettingsRoot->SetContent(BuildSettings());
    }
}

TSharedRef<SWidget> SMistLandCharacterFrontEnd::MakeSlider(
    const FString& Key, const FString& Label)
{
    if (!Sliders.Contains(Key))
    {
        Sliders.Add(Key, 0.5f);
    }
    return SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 3)
        [
            SNew(STextBlock)
            .Text_Lambda([this, Key, Label]()
            {
                return FText::FromString(FString::Printf(
                    TEXT("%s    %d"), *Label,
                    FMath::RoundToInt(Sliders.FindRef(Key) * 100.0f)));
            })
            .ColorAndOpacity(FSlateColor(Muted))
        ]
        + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 13)
        [
            SNew(SSlider)
            .Value_Lambda([this, Key]()
            {
                return Sliders.FindRef(Key);
            })
            .OnValueChanged_Lambda([this, Key](float Value)
            {
                const float Normalized = FMath::Clamp(Value, 0.0f, 1.0f);
                Sliders.Add(Key, Normalized);
                if (Key == TEXT("C00_07"))
                {
                    Appearance.AgeAppearance = Normalized;
                }
                else if (Key.StartsWith(TEXT("C05_")))
                {
                    Appearance.BodySliders.Add(FName(*Key), Normalized);
                }
                else
                {
                    Appearance.FaceSliders.Add(FName(*Key), Normalized);
                }
                EmitAppearanceEdited();
            })
        ];
}

TSharedRef<SWidget> SMistLandCharacterFrontEnd::MakePresets(
    const FString& Title, int32 Count)
{
    TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
    for (int32 Index = 0; Index < Count; ++Index)
    {
        Row->AddSlot().FillWidth(1).Padding(1, 3, 1, 10)
        [
            SNew(SButton)
            .Text(FText::AsNumber(Index + 1))
            .HAlign(HAlign_Center)
            .ContentPadding(FMargin(4, 10))
            .ButtonColorAndOpacity_Lambda([this, Index]()
            {
                return SelectedPresets.FindRef(ActiveCategory) == Index
                    ? Active : Inactive;
            })
            .OnClicked_Lambda([this, Index]()
            {
                SelectedPresets.Add(ActiveCategory, Index);
                if (ActiveCategory == 0)
                {
                    Appearance.FacePresetId = FName(*FString::Printf(TEXT("Face_%02d"), Index + 1));
                }
                else if (ActiveCategory == 5)
                {
                    Appearance.BodyPresetId = FName(*FString::Printf(TEXT("Body_%02d"), Index + 1));
                }
                EmitAppearanceEdited();
                return FReply::Handled();
            })
        ];
    }

    return SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 7)
        [
            SNew(STextBlock)
            .Text(FText::FromString(Title))
            .ColorAndOpacity(FSlateColor(Gold))
        ]
        + SVerticalBox::Slot().AutoHeight()
        [
            Row
        ];
}

TSharedRef<SWidget> SMistLandCharacterFrontEnd::MakePalette(bool bSkin)
{
    const TArray<FLinearColor> Swatches = bSkin
        ? TArray<FLinearColor>{
            FLinearColor(0.98f, 0.85f, 0.77f), FLinearColor(0.89f, 0.68f, 0.56f),
            FLinearColor(0.75f, 0.48f, 0.33f), FLinearColor(0.54f, 0.31f, 0.23f),
            FLinearColor(0.31f, 0.18f, 0.14f)}
        : TArray<FLinearColor>{
            FLinearColor(0.09f, 0.06f, 0.08f), FLinearColor(0.42f, 0.24f, 0.18f),
            FLinearColor(0.87f, 0.71f, 0.45f), FLinearColor(0.76f, 0.75f, 0.79f),
            FLinearColor(0.53f, 0.18f, 0.31f)};

    TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
    for (int32 Index = 0; Index < Swatches.Num(); ++Index)
    {
        Row->AddSlot().FillWidth(1).Padding(1, 4, 1, 10)
        [
            SNew(SButton)
            .Text(FText::FromString(TEXT(" ")))
            .ContentPadding(FMargin(8.0f, 8.0f))
            .ButtonColorAndOpacity(Swatches[Index])
            .OnClicked_Lambda([this, bSkin, Index, Color = Swatches[Index]]()
            {
                if (bSkin)
                {
                    SkinColorIndex = Index;
                    Appearance.SkinTone = Color;
                }
                else
                {
                    HairColorIndex = Index;
                    Appearance.HairColor = Color;
                }
                EmitAppearanceEdited();
                return FReply::Handled();
            })
        ];
    }

    return SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight()
        [
            SNew(STextBlock)
            .Text(FText::FromString(bSkin ? TEXT("TOM DE PELE") : TEXT("COR DO CABELO")))
            .ColorAndOpacity(FSlateColor(Gold))
        ]
        + SVerticalBox::Slot().AutoHeight()
        [
            Row
        ];
}

TSharedRef<SWidget> SMistLandCharacterFrontEnd::BuildSettings()
{
    TSharedRef<SVerticalBox> Fields = SNew(SVerticalBox);
    const FString Group = Categories[ActiveCategory];

    Fields->AddSlot().AutoHeight().Padding(0, 0, 0, 14)
    [
        SNew(STextBlock)
        .Text(FText::FromString(Group.ToUpper()))
        .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 16))
        .ColorAndOpacity(FSlateColor(Gold))
    ];

    Fields->AddSlot().AutoHeight()
    [
        MakePresets(TEXT("ESTILOS"), 5)
    ];

    if (ActiveCategory == 0 || ActiveCategory == 5)
    {
        Fields->AddSlot().AutoHeight()[MakePalette(true)];
    }
    if (ActiveCategory == 1)
    {
        Fields->AddSlot().AutoHeight()[MakePalette(false)];
    }

    TArray<FString> Labels;
    switch (ActiveCategory)
    {
    case 0: Labels = {TEXT("Largura do rosto"), TEXT("Altura do rosto"),
                     TEXT("Macas do rosto"), TEXT("Mandibula"), TEXT("Queixo"),
                     TEXT("Tamanho do nariz"), TEXT("Labios"),
                     TEXT("Idade aparente")}; break;
    case 1: Labels = {TEXT("Volume"), TEXT("Comprimento"),
                     TEXT("Franja"), TEXT("Ondulacao")}; break;
    case 2: Labels = {TEXT("Abertura"), TEXT("Distancia"),
                     TEXT("Inclinacao"), TEXT("Profundidade"),
                     TEXT("Tamanho da iris")}; break;
    case 3: Labels = {TEXT("Altura"), TEXT("Espessura"),
                     TEXT("Curvatura"), TEXT("Inclinacao")}; break;
    case 4: Labels = {TEXT("Intensidade"), TEXT("Tamanho"),
                     TEXT("Posicao X"), TEXT("Posicao Y")}; break;
    case 5: Labels = {TEXT("Altura"), TEXT("Ombros"), TEXT("Torso"),
                     TEXT("Cintura"), TEXT("Bracos"),
                     TEXT("Pernas"), TEXT("Proporcao corporal")}; break;
    case 6: Labels = {TEXT("Ajuste"), TEXT("Detalhes"),
                     TEXT("Brilho")}; break;
    default: Labels = {TEXT("Tamanho"), TEXT("Posicao"),
                       TEXT("Intensidade")}; break;
    }

    // Channel keys survive localization and changing visible labels.
    for (int32 ControlIndex = 0; ControlIndex < Labels.Num(); ++ControlIndex)
    {
        const FString ChannelKey = FString::Printf(
            TEXT("C%02d_%02d"), ActiveCategory, ControlIndex);
        Fields->AddSlot().AutoHeight()
        [
            MakeSlider(ChannelKey, Labels[ControlIndex])
        ];
    }
    Fields->AddSlot().AutoHeight().Padding(0, 12, 0, 5)
    [
        SNew(STextBlock)
        .Text(FText::FromString(
            TEXT("As mudancas ficarao visiveis no avatar quando os assets de morph/hair/skin forem conectados.")))
        .AutoWrapText(true)
        .ColorAndOpacity(FSlateColor(Muted))
    ];
    return Fields;
}

void SMistLandCharacterFrontEnd::SubmitCharacterPreview()
{
    if (!FeedbackText.IsValid() || !CharacterNameInput.IsValid())
    {
        return;
    }
    const FString Name = CharacterNameInput->GetText().ToString().TrimStartAndEnd();
    if (Name.Len() < 3 || Name.Len() > 24 ||
        !(Name[0] >= TEXT('A') && Name[0] <= TEXT('Z')) &&
        !(Name[0] >= TEXT('a') && Name[0] <= TEXT('z')))
    {
        SetServiceStatus(TEXT("Use de 3 a 24 caracteres, comecando por uma letra."));
        return;
    }
    for (const TCHAR Ch : Name)
    {
        const bool bValid = (Ch >= TEXT('A') && Ch <= TEXT('Z')) ||
            (Ch >= TEXT('a') && Ch <= TEXT('z')) ||
            (Ch >= TEXT('0') && Ch <= TEXT('9')) || Ch == TEXT('_');
        if (!bValid)
        {
            SetServiceStatus(TEXT("Nome deve conter apenas letras, numeros ou _."));
            return;
        }
    }
    // If the earlier list request failed, still let the server attempt
    // creation: SQL UNIQUE keys and the per-account lock enforce ownership
    // and occupied/VIP slots. Never claim success before HTTP 201.
    SetServiceStatus(TEXT("Solicitando criacao ao banco do jogo..."));
    CreateCharacterRequested.ExecuteIfBound(
        PendingCreateSlot, Name, SelectedClass, SelectedBody);
}

void SMistLandCharacterFrontEnd::EmitAppearanceEdited()
{
    AppearanceEdited.ExecuteIfBound(Appearance);
}
