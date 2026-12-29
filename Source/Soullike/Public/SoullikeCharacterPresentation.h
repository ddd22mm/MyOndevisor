#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Components/ActorComponent.h"
#include "SoullikeCharacterPresentation.generated.h"

class USkeletalMesh;
class USkeletalMeshComponent;
class UAnimSequence;
class USoundBase;

UENUM()
enum class ESoullikeMotion : uint8
{
    Idle, Walk, Jump, Light, Heavy, Dodge, Heal, Guard, SwitchWeapon, Shoot, Hit, Death,
    PawWarning, PawScratch, PounceWarning, Pounce, BarkWarning, Bark,
    TrackWarning, Track, GrabWarning, Grab, Recovery
};

/** Presentation only. Supply in-place clips on the supplied mesh's skeleton.
 * Native combat owns movement, attack commit times, damage and interruption. */
UCLASS()
class SOULLIKE_API USoullikeCharacterPresentation : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, Category="Rig") TSoftObjectPtr<USkeletalMesh> Mesh;
    UPROPERTY(EditAnywhere, Category="Rig") FTransform MeshTransform = FTransform(FRotator(0,-90,0), FVector(0,0,-90));
    UPROPERTY(EditAnywhere, Category="Rig") FName SwordSocket = TEXT("hand_r");
    UPROPERTY(EditAnywhere, Category="Rig") FName BowSocket = TEXT("hand_l");
    UPROPERTY(EditAnywhere, Category="Rig") FTransform SwordTransform = FTransform(FRotator(0,-90,0));
    UPROPERTY(EditAnywhere, Category="Rig") FTransform BowTransform;
    UPROPERTY(EditAnywhere, Category="Animation") TMap<ESoullikeMotion,TSoftObjectPtr<UAnimSequence>> Clips;
    UPROPERTY(EditAnywhere, Category="Audio") TMap<ESoullikeMotion,TSoftObjectPtr<USoundBase>> Sounds;
};

/** Applies replacement art without requiring a gameplay Blueprint or editing shared assets. */
UCLASS(ClassGroup=(Soullike))
class SOULLIKE_API USoullikePresentationComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    bool Configure(USkeletalMeshComponent* Target, USoullikeCharacterPresentation* Profile);
    void Play(ESoullikeMotion Motion, UAnimSequence* Fallback = nullptr, bool bLoop = false, float Duration = 0.f);
    bool HasCustomRig() const { return Presentation != nullptr; }
private:
    UPROPERTY(Transient) TObjectPtr<USkeletalMeshComponent> Body;
    UPROPERTY(Transient) TObjectPtr<USoullikeCharacterPresentation> Presentation;
    UPROPERTY(Transient) TMap<ESoullikeMotion,TObjectPtr<UAnimSequence>> LoadedClips;
    UPROPERTY(Transient) TMap<ESoullikeMotion,TObjectPtr<USoundBase>> LoadedSounds;
};
