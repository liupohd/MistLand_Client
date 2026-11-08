#pragma once

#include "CoreMinimal.h"
#include "MistLandAppearanceTypes.generated.h"

/**
 * Data-only, versioned appearance definition. Used by creation, selection,
 * character persistence and world spawn. No MetaHuman plugin dependency:
 * built assets can use MetaHuman Collections or an optimized assembled BP.
 */
USTRUCT(BlueprintType)
struct FMistLandAppearanceProfile
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="MistLand|Appearance")
    int32 SchemaVersion = 1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="MistLand|Appearance")
    FName BaseBodyId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="MistLand|Appearance")
    FName FacePresetId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="MistLand|Appearance")
    FName BodyPresetId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="MistLand|Appearance", meta=(ClampMin="0.0", ClampMax="1.0"))
    float AgeAppearance = 0.5f;

    /** Named, normalized creation sliders; baked/custom morph target bindings decide what changes visually. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="MistLand|Appearance")
    TMap<FName, float> FaceSliders;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="MistLand|Appearance")
    TMap<FName, float> BodySliders;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="MistLand|Appearance")
    FLinearColor SkinTone = FLinearColor(0.79f, 0.56f, 0.45f, 1.0f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="MistLand|Appearance")
    FLinearColor EyeColor = FLinearColor(0.23f, 0.19f, 0.15f, 1.0f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="MistLand|Appearance")
    FLinearColor HairColor = FLinearColor(0.14f, 0.09f, 0.07f, 1.0f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="MistLand|Appearance")
    FName HairStyleId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="MistLand|Appearance")
    FName BrowStyleId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="MistLand|Appearance")
    FName OutfitStyleId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="MistLand|Appearance")
    FName AccessoryStyleId = NAME_None;
};
