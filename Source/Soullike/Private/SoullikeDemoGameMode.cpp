#include "SoullikeDemoGameMode.h"
#include "SoullikeDemoCharacter.h"
#include "SoullikeTrainingEnemy.h"
#include "SoullikeDemoSettings.h"
#include "SoullikeDogBoss.h"
#include "SoullikeArenaDressing.h"
#include "SoullikeInputBindings.h"
#include "SoullikeRoyalTomb.h"
#include "SoullikePlayerController.h"
#include "Engine/World.h"
#include "Engine/TextRenderActor.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "ImageUtils.h"
#include "Engine/Texture2D.h"
#include "Misc/Paths.h"

ASoullikeDemoGameMode::ASoullikeDemoGameMode()
{
    DefaultPawnClass = ASoullikeDemoCharacter::StaticClass();
    HUDClass = ASoullikeDemoHUD::StaticClass();
    PlayerControllerClass = ASoullikePlayerController::StaticClass();
}

void ASoullikeDemoGameMode::BeginPlay()
{
    Super::BeginPlay();
    // Reuse the C++ sample arena in memory; never rewrite its map or the old BP arena.
    if (!GetDefault<USoullikeDemoSettings>()->bDogBossEncounter) return;
    if (!GetWorld()->GetMapName().Contains(TEXT("L_CPPDemo"))) return;
    bool bHasDressing = false;
    for (TActorIterator<ASoullikeArenaDressing> It(GetWorld()); It; ++It) { bHasDressing = true; break; }
    if (!bHasDressing) GetWorld()->SpawnActor<ASoullikeArenaDressing>();
    for (TActorIterator<ASoullikeTrainingEnemy> It(GetWorld()); It; ++It) It->Destroy();
    for (TActorIterator<ATextRenderActor> It(GetWorld()); It; ++It)
        if (It->GetTextRender()->Text.ToString().Contains(TEXT("IMAE"))
            || It->GetTextRender()->Text.ToString().Contains(TEXT("JANGSEUNG"))) It->SetActorHiddenInGame(true);
    for (TActorIterator<ASoullikeDogBoss> It(GetWorld()); It; ++It) return;
    FActorSpawnParameters Spawn;
    Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
    GetWorld()->SpawnActor<ASoullikeDogBoss>(ASoullikeDogBoss::StaticClass(),FVector(350,0,100),FRotator(0,180,0),Spawn);
}

void ASoullikeDemoHUD::BeginPlay()
{
    Super::BeginPlay();
    const FString Directory = FPaths::ProjectContentDir()/TEXT("CppDemo/UI");
    PlayerFrame = FImageUtils::ImportFileAsTexture2D(Directory/TEXT("player_frame.png"));
    BossFrame = FImageUtils::ImportFileAsTexture2D(Directory/TEXT("boss_frame.png"));
    EnemyFrame = FImageUtils::ImportFileAsTexture2D(Directory/TEXT("enemy_frame.png"));
    if (!PlayerFrame || !BossFrame || !EnemyFrame)
        UE_LOG(LogTemp,Error,TEXT("Soullike: missing source HUD PNG under %s"),*Directory);
}

void ASoullikeDemoHUD::DrawMeter(UTexture2D* Frame, float X, float Y, float Width, const FVector4& Track, float Value, const FLinearColor& Color)
{
    if (!Frame) return;
    const float Height = Width*float(Frame->GetSizeY())/FMath::Max(1,Frame->GetSizeX());
    const float TrackX = X+Width*Track.X;
    const float TrackY = Y+Height*Track.Y;
    DrawRect(FLinearColor(.012f,.018f,.018f,.95f),TrackX,TrackY,Width*Track.Z,Height*Track.W);
    DrawRect(Color,TrackX,TrackY,Width*Track.Z*FMath::Clamp(Value,0.f,1.f),Height*Track.W);
}

void ASoullikeDemoHUD::DrawHUD()
{
    Super::DrawHUD();
    const auto* Player = Cast<ASoullikeDemoCharacter>(GetOwningPawn());
    if (!Canvas || !Player) return;
    const auto* C = Player->Combat.Get();
    const auto* Settings = GetDefault<USoullikeDemoSettings>();
    const float PlayerWidth = FMath::Clamp(Canvas->ClipX*.35f,280.f,560.f);
    const float PlayerHeight = PlayerWidth/3.f;
    const float PlayerX = Canvas->ClipX*.015f;
    const float PlayerY = 64.f;
    // Track geometry matches the unmodified source preview HTML / transparent PNG.
    DrawMeter(PlayerFrame,PlayerX,PlayerY,PlayerWidth,FVector4(.2099f,.3605f,.67f,.1077f),C->Health/FMath::Max(1.f,Settings->MaxHealth),FLinearColor(.57f,.16f,.12f));
    DrawMeter(PlayerFrame,PlayerX,PlayerY,PlayerWidth,FVector4(.1975f,.5856f,.5916f,.0773f),C->Stamina/FMath::Max(1.f,Settings->MaxStamina),FLinearColor(.28f,.45f,.29f));
    if (PlayerFrame) DrawTexture(PlayerFrame,PlayerX,PlayerY,PlayerWidth,PlayerHeight,0,0,1,1,FLinearColor::White,BLEND_Translucent);
    DrawText(FString::Printf(TEXT("HP %.0f | ST %.0f | Heal %d | Arrows %d | %s"),C->Health,C->Stamina,C->Heals,C->Arrows,C->bBowEquipped?TEXT("BOW"):TEXT("SWORD")),FLinearColor(.9f,.83f,.68f),PlayerX+PlayerWidth*.21f,PlayerY+PlayerHeight*.15f,GEngine->GetSmallFont());
    DrawText(FSoullikeInputBindings::MovementHelp(),FLinearColor::White,24,16,GEngine->GetSmallFont());
    DrawText(FSoullikeInputBindings::CombatHelp(),FLinearColor::White,24,32,GEngine->GetSmallFont());
    DrawText(FSoullikeInputBindings::WeaponHelp(),FLinearColor::White,24,48,GEngine->GetSmallFont());
    for (TActorIterator<ASoullikeTrainingEnemy> It(GetWorld()); It; ++It)
    {
        if (It->Health <= 0.f) continue;
        if (FVector::Dist2D(Player->GetActorLocation(),It->GetActorLocation()) > 1700.f) continue;
        FVector2D Screen;
        if (!GetOwningPlayerController()->ProjectWorldLocationToScreen(It->GetActorLocation()+FVector(0,0,135),Screen)) continue;
        const float Width = 210.f;
        DrawMeter(EnemyFrame,Screen.X-Width*.5f,Screen.Y,Width,FVector4(.04972f,.47376f,.90009f,.05111f),It->Health/100.f,FLinearColor(.57f,.16f,.12f));
        if (EnemyFrame) DrawTexture(EnemyFrame,Screen.X-Width*.5f,Screen.Y,Width,Width/3.f,0,0,1,1,FLinearColor::White,BLEND_Translucent);
    }
    for (TActorIterator<ASoullikeDogBoss> It(GetWorld()); It; ++It)
    {
        if (ASoullikeRoyalTomb::IsRoyalTomb(GetWorld()) && (!It->IsEngaged() || It->IsDefeated())) continue;
        const float Width = FMath::Min(1100.f,Canvas->ClipX*.82f);
        const float X = (Canvas->ClipX-Width)*.5f;
        const float Height = Width/3.f;
        const float FrameY = Canvas->ClipY-Height-8.f;
        const float BossY = FrameY+Height*.66f;
        DrawMeter(BossFrame,X,FrameY,Width,FVector4(.1234f,.46685f,.75276f,.08564f),It->Health/FMath::Max(1.f,It->MaxHealth),FLinearColor(.57f,.16f,.12f));
        if (BossFrame) DrawTexture(BossFrame,X,FrameY,Width,Height,0,0,1,1,FLinearColor::White,BLEND_Translucent);
        DrawText(FString::Printf(TEXT("DOG - Royal tomb approach     %.0f / %.0f"),It->Health,It->MaxHealth),FLinearColor(.9f,.83f,.68f),X+Width*.13f,FrameY+Height*.37f,GEngine->GetMediumFont());
        if (It->IsDefeated())
            DrawText(TEXT("DOG DEFEATED - E at checkpoint: retry (development encounter)"),FLinearColor::Green,X,BossY+24,GEngine->GetSmallFont());
        else if (It->State == ESoullikeBossState::Telegraph || It->State == ESoullikeBossState::Attacking)
            DrawText(It->GetPatternLabel(),It->State == ESoullikeBossState::Telegraph ? FLinearColor::Yellow : FLinearColor::Red,X,BossY+24,GEngine->GetSmallFont());
        else if (It->State == ESoullikeBossState::Recovery)
            DrawText(TEXT("RECOVERY - counterattack opening"),FLinearColor::Green,X,BossY+24,GEngine->GetSmallFont());
        else DrawText(TEXT("Royal tomb approach - Dog"),FLinearColor::White,X,BossY+24,GEngine->GetSmallFont());
    }
    if (const auto* Tomb = ASoullikeRoyalTomb::Find(GetWorld()))
    {
        DrawText(Tomb->GetAreaLabel(),FLinearColor(.88f,.81f,.65f),Canvas->ClipX*.46f,28,GEngine->GetMediumFont());
        DrawRect(FLinearColor(.025f,.035f,.035f,.72f),22,Canvas->ClipY-63,Canvas->ClipX*.72f,37);
        DrawText(Tomb->GetObjective(),FLinearColor(.94f,.90f,.79f),34,Canvas->ClipY-54,GEngine->GetSmallFont());
    }
    if (C->Health <= 0.f) DrawText(TEXT("DEAD - Press E to respawn at checkpoint"),FLinearColor::Red,Canvas->ClipX*.25f,Canvas->ClipY*.5f,GEngine->GetMediumFont(),1.3f);
    DrawLine(Canvas->ClipX*.5f-6,Canvas->ClipY*.5f,Canvas->ClipX*.5f+6,Canvas->ClipY*.5f,FLinearColor::White);
    DrawLine(Canvas->ClipX*.5f,Canvas->ClipY*.5f-6,Canvas->ClipX*.5f,Canvas->ClipY*.5f+6,FLinearColor::White);
}
