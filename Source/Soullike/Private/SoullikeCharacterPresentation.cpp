#include "SoullikeCharacterPresentation.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

bool USoullikePresentationComponent::Configure(USkeletalMeshComponent* Target, USoullikeCharacterPresentation* Profile)
{
    Body = Target;
    Presentation = nullptr;
    LoadedClips.Empty();
    LoadedSounds.Empty();
    if (!Body || !Profile) return false;
    USkeletalMesh* Mesh = Profile->Mesh.LoadSynchronous();
    if (!Mesh)
    {
        UE_LOG(LogTemp, Warning, TEXT("Soullike: presentation %s has no loadable mesh; keeping placeholder."), *Profile->GetPathName());
        return false;
    }
    Body->SetSkeletalMesh(Mesh);
    Body->SetRelativeTransform(Profile->MeshTransform);
    Body->SetAnimationMode(EAnimationMode::AnimationSingleNode);
    Body->SetAnimation(nullptr);
    Presentation = Profile;
    // Load the small encounter set before combat, rather than hitching at first strike.
    for (const auto& Entry : Profile->Clips)
        if (UAnimSequence* Clip = Entry.Value.LoadSynchronous()) LoadedClips.Add(Entry.Key,Clip);
    for (const auto& Entry : Profile->Sounds)
        if (USoundBase* Sound = Entry.Value.LoadSynchronous()) LoadedSounds.Add(Entry.Key,Sound);
    return true;
}

void USoullikePresentationComponent::Play(ESoullikeMotion Motion, UAnimSequence* Fallback, bool bLoop, float Duration)
{
    if (!Body) return;
    if (!bLoop)
        if (const auto* Sound = LoadedSounds.Find(Motion))
            UGameplayStatics::PlaySoundAtLocation(this,Sound->Get(),GetOwner()->GetActorLocation());
    UAnimSequence* Clip = Fallback;
    if (Presentation)
    {
        const auto* Asset = LoadedClips.Find(Motion);
        Clip = Asset ? Asset->Get() : nullptr;
        // An unfilled slot holds the last pose. Never play mannequin clips on a replacement rig.
        if (!Clip) { Body->Stop(); return; }
    }
    if (!Clip) return;
    if (!Body->GetSkeletalMeshAsset() || Clip->GetSkeleton() != Body->GetSkeletalMeshAsset()->GetSkeleton())
    {
        UE_LOG(LogTemp, Warning, TEXT("Soullike: incompatible animation %s on %s; clip skipped."), *Clip->GetPathName(), *GetOwner()->GetName());
        Body->Stop();
        return;
    }
    Body->PlayAnimation(Clip,bLoop);
    Body->SetPlayRate(!bLoop && Duration > KINDA_SMALL_NUMBER ? Clip->GetPlayLength()/Duration : 1.f);
}
