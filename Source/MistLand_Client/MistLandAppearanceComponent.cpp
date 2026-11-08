#include "MistLandAppearanceComponent.h"

#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
float Normalized(float Value)
{
    return FMath::IsFinite(Value) ? FMath::Clamp(Value, 0.0f, 1.0f) : 0.5f;
}

FLinearColor SafeColor(const FLinearColor& Color)
{
    return FLinearColor(
        Normalized(Color.R),
        Normalized(Color.G),
        Normalized(Color.B),
        1.0f);
}
}

UMistLandAppearanceComponent::UMistLandAppearanceComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UMistLandAppearanceComponent::ApplyAppearance(
    const FMistLandAppearanceProfile& NewAppearance)
{
    Appearance = NewAppearance;
    Appearance.SchemaVersion = 1;
    Appearance.AgeAppearance = Normalized(Appearance.AgeAppearance);
    Appearance.SkinTone = SafeColor(Appearance.SkinTone);
    Appearance.EyeColor = SafeColor(Appearance.EyeColor);
    Appearance.HairColor = SafeColor(Appearance.HairColor);

    for (TPair<FName, float>& Entry : Appearance.FaceSliders)
    {
        Entry.Value = Normalized(Entry.Value);
    }
    for (TPair<FName, float>& Entry : Appearance.BodySliders)
    {
        Entry.Value = Normalized(Entry.Value);
    }

    ApplyMorphsAndColors();
    // Collection/Instance selection or wardrobe swapping is a project
    // Blueprint responsibility until assembled assets are imported.
    OnAppearanceAssetChoicesChanged(Appearance);
}

void UMistLandAppearanceComponent::SetFaceSlider(
    FName SliderKey, float NormalizedValue)
{
    if (SliderKey.IsNone())
    {
        return;
    }
    Appearance.FaceSliders.Add(SliderKey, Normalized(NormalizedValue));
    ApplyMorphsAndColors();
}

void UMistLandAppearanceComponent::SetBodySlider(
    FName SliderKey, float NormalizedValue)
{
    if (SliderKey.IsNone())
    {
        return;
    }
    Appearance.BodySliders.Add(SliderKey, Normalized(NormalizedValue));
    ApplyMorphsAndColors();
}

void UMistLandAppearanceComponent::ApplyMorphsAndColors()
{
    for (const FMistLandMorphBinding& Binding : MorphBindings)
    {
        ApplyOneMorph(Binding);
    }

    for (const FMistLandColorBinding& Binding : ColorBindings)
    {
        ApplyOneColor(Binding);
    }
}

void UMistLandAppearanceComponent::ApplyOneMorph(
    const FMistLandMorphBinding& Binding)
{
    USkeletalMeshComponent* Mesh = Binding.Mesh == EMistLandAppearanceMesh::Face
        ? FaceMesh.Get() : BodyMesh.Get();

    if (!IsValid(Mesh) || !Mesh->GetSkeletalMeshAsset() ||
        Binding.SliderKey.IsNone() || Binding.MorphTarget.IsNone())
    {
        return;
    }

    const TMap<FName, float>& Source =
        Binding.Mesh == EMistLandAppearanceMesh::Face
            ? Appearance.FaceSliders : Appearance.BodySliders;

    if (!Mesh->GetSkeletalMeshAsset()->FindMorphTarget(Binding.MorphTarget))
    {
        // Do not report a morph as applied when the imported asset lacks it.
        return;
    }

    const float* Value = Source.Find(Binding.SliderKey);
    // Unspecified slider is neutral, not an arbitrary extreme.
    const float Alpha = Value ? Normalized(*Value) : 0.5f;
    const float Weight = FMath::Lerp(
        Binding.MinimumWeight, Binding.MaximumWeight, Alpha);
    Mesh->SetMorphTarget(Binding.MorphTarget, Weight);
}

void UMistLandAppearanceComponent::ApplyOneColor(
    const FMistLandColorBinding& Binding)
{
    USkeletalMeshComponent* Mesh = Binding.Mesh == EMistLandAppearanceMesh::Face
        ? FaceMesh.Get() : BodyMesh.Get();

    if (!IsValid(Mesh) || Binding.MaterialParameter.IsNone() ||
        Binding.MaterialIndex < 0 ||
        Binding.MaterialIndex >= Mesh->GetNumMaterials())
    {
        return;
    }

    const FLinearColor* Chosen = &Appearance.SkinTone;
    switch (Binding.Color)
    {
    case EMistLandAppearanceColor::Eyes:
        Chosen = &Appearance.EyeColor;
        break;
    case EMistLandAppearanceColor::Hair:
        Chosen = &Appearance.HairColor;
        break;
    default:
        break;
    }

    // Reuse existing MID when slider values change; avoid allocating a
    // new dynamic material instance every time the player drags a slider.
    UMaterialInstanceDynamic* Dynamic =
        Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(Binding.MaterialIndex));
    if (!Dynamic)
    {
        Dynamic = Mesh->CreateDynamicMaterialInstance(Binding.MaterialIndex);
    }
    if (Dynamic)
    {
        Dynamic->SetVectorParameterValue(Binding.MaterialParameter, *Chosen);
    }
}
