#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MistLandAppearanceTypes.h"
#include "MistLandAppearanceComponent.generated.h"

class USkeletalMeshComponent;

/** An explicit project binding: source sliders are not automatically MetaHuman Creator controls. */
UENUM(BlueprintType)
enum class EMistLandAppearanceMesh : uint8
{
    Face,
    Body
};

UENUM(BlueprintType)
enum class EMistLandAppearanceColor : uint8
{
    Skin,
    Eyes,
    Hair
};

USTRUCT(BlueprintType)
struct FMistLandMorphBinding
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    EMistLandAppearanceMesh Mesh = EMistLandAppearanceMesh::Face;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FName SliderKey = NAME_None;

    /** Must exist on the assigned SkeletalMesh, exported/baked by the art pipeline. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FName MorphTarget = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float MinimumWeight = -1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float MaximumWeight = 1.0f;
};

USTRUCT(BlueprintType)
struct FMistLandColorBinding
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    EMistLandAppearanceMesh Mesh = EMistLandAppearanceMesh::Face;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    EMistLandAppearanceColor Color = EMistLandAppearanceColor::Skin;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0"))
    int32 MaterialIndex = 0;

    /** Bind only if the MetaHuman material actually exposes this parameter. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FName MaterialParameter = NAME_None;
};

/**
 * Apply validated appearance to imported, assembled MetaHuman meshes.
 * Does not force MetaHuman rig/LOD behavior or depend on experimental plugins.
 * Can be added to a real 3D actor Blueprint inside the creation scene.
 */
UCLASS(ClassGroup=(MistLand), meta=(BlueprintSpawnableComponent))
class MISTLAND_CLIENT_API UMistLandAppearanceComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UMistLandAppearanceComponent();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="MistLand|Meshes")
    TObjectPtr<USkeletalMeshComponent> FaceMesh = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="MistLand|Meshes")
    TObjectPtr<USkeletalMeshComponent> BodyMesh = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="MistLand|Bindings")
    TArray<FMistLandMorphBinding> MorphBindings;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="MistLand|Bindings")
    TArray<FMistLandColorBinding> ColorBindings;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="MistLand|Appearance")
    FMistLandAppearanceProfile Appearance;

    UFUNCTION(BlueprintCallable, Category="MistLand|Appearance")
    void ApplyAppearance(const FMistLandAppearanceProfile& NewAppearance);

    UFUNCTION(BlueprintCallable, Category="MistLand|Appearance")
    void SetFaceSlider(FName SliderKey, float NormalizedValue);

    UFUNCTION(BlueprintCallable, Category="MistLand|Appearance")
    void SetBodySlider(FName SliderKey, float NormalizedValue);

    UFUNCTION(BlueprintCallable, Category="MistLand|Appearance")
    void ApplyMorphsAndColors();

    /** Hook for MetaHuman Collection slot selection, hair, wardrobe and body rig. */
    UFUNCTION(BlueprintImplementableEvent, Category="MistLand|Appearance")
    void OnAppearanceAssetChoicesChanged(const FMistLandAppearanceProfile& NewAppearance);

private:
    void ApplyOneMorph(const FMistLandMorphBinding& Binding);
    void ApplyOneColor(const FMistLandColorBinding& Binding);
};
