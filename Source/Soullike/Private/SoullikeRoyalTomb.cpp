#include "SoullikeRoyalTomb.h"
#include "SoullikeDemoCharacter.h"
#include "SoullikeDogBoss.h"
#include "SoullikeDemoSettings.h"
#include "SoullikeTreeCatalog.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "KismetProceduralMeshLibrary.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

namespace RoyalTomb
{
    static const FVector Altars[] = {{250,-650,0},{6800,-1000,0},{16600,-950,0}};
    static float Smooth(float A, float B, float X)
    {
        const float T=FMath::Clamp((X-A)/(B-A),0.f,1.f);
        return T*T*(3.f-2.f*T);
    }
    static UMaterialInterface* Material(const TCHAR* Name)
    {
        return LoadObject<UMaterialInterface>(nullptr,*(FString(TEXT("/Game/RoyalTomb/Materials/MI_RT_"))+Name));
    }
}

ASoullikeRoyalTomb::ASoullikeRoyalTomb()
{
    PrimaryActorTick.bCanEverTick=true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
    Terrain=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("WalkableTerrain"));
    Terrain->SetupAttachment(RootComponent);
    Terrain->bUseComplexAsSimpleCollision=true;
    Roofs=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("CurvedTileRoofs"));
    Roofs->SetupAttachment(RootComponent);
    Roofs->bUseComplexAsSimpleCollision=true;
    Understory=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("ForestFloorGrass"));
    Understory->SetupAttachment(RootComponent);
    Understory->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    MakeInstances(TEXT("Stone"),TEXT("Cube"));
    MakeInstances(TEXT("DarkStone"),TEXT("Cube"));
    MakeInstances(TEXT("Wood"),TEXT("Cube"));
    MakeInstances(TEXT("Red"),TEXT("Cube"));
    MakeInstances(TEXT("Green"),TEXT("Cube"));
    MakeInstances(TEXT("Gold"),TEXT("Cube"),false);
    MakeInstances(TEXT("Roof"),TEXT("Cube"));
    MakeInstances(TEXT("Tile"),TEXT("Cylinder"),false);
    MakeInstances(TEXT("Pillar"),TEXT("Cylinder"));
    MakeInstances(TEXT("StoneRound"),TEXT("Sphere"));
    MakeInstances(TEXT("Rock"),TEXT("Sphere"));
    MakeInstances(TEXT("Mound"),TEXT("Sphere"));
    MakeInstances(TEXT("Glow"),TEXT("Sphere"),false);
    MakeInstances(TEXT("Water"),TEXT("Cube"),false);
    Pines=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("TreeGenPineForest"));
    Pines->SetupAttachment(RootComponent);
    Pines->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    DogGate=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DogCourtyardGate"));
    DogGate->SetupAttachment(RootComponent);
    ShortcutGate=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("InnerShortcutGate"));
    ShortcutGate->SetupAttachment(RootComponent);
}

UInstancedStaticMeshComponent* ASoullikeRoyalTomb::MakeInstances(const TCHAR* Name, const TCHAR* Shape, bool bCollision)
{
    auto* Part=CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
    Part->SetupAttachment(RootComponent);
    Part->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*(FString(TEXT("/Engine/BasicShapes/"))+Shape)));
    Part->SetCollisionEnabled(bCollision?ECollisionEnabled::QueryAndPhysics:ECollisionEnabled::NoCollision);
    Part->SetCollisionResponseToAllChannels(ECR_Block);
    Part->SetGenerateOverlapEvents(false);
    InstanceGroups.Add(Part);
    Groups.Add(FName(Name),Part);
    return Part;
}

float ASoullikeRoyalTomb::GroundHeight(float X, float Y)
{
    using namespace RoyalTomb;
    const float Rise=Smooth(3000,13500,X)*520.f+Smooth(15400,20400,X)*1050.f;
    const float Side=Smooth(1500,5400,FMath::Abs(Y));
    const float Ripples=(FMath::Sin(X*.0007f)*145.f+FMath::Cos(Y*.0011f)*100.f)*Side;
    const float Banks=Smooth(5500,8500,FMath::Abs(Y))*1900.f;
    const float Rear=Smooth(24700,29000,X)*2400.f;
    const float StreamX=1700.f+FMath::Sin(Y*.0007f)*190.f;
    const float Stream=-110.f*(1.f-Smooth(110,310,FMath::Abs(X-StreamX)));
    return Rise+Ripples+Banks+Rear+Stream;
}

bool ASoullikeRoyalTomb::IsRoyalTomb(const UWorld* World)
{
    return World && World->GetMapName().Contains(TEXT("L_RoyalTomb"));
}
ASoullikeRoyalTomb* ASoullikeRoyalTomb::Find(const UWorld* World)
{
    if (IsRoyalTomb(World)) for (TActorIterator<ASoullikeRoyalTomb> It(World);It;++It) return *It;
    return nullptr;
}

void ASoullikeRoyalTomb::Box(const TCHAR* Group,FVector Center,FVector Size,float Yaw)
{
    if (auto** Part=Groups.Find(FName(Group))) (*Part)->AddInstance(FTransform(FRotator(0,Yaw,0),Center,Size/100.f));
}
void ASoullikeRoyalTomb::Ellipsoid(const TCHAR* Group,FVector Center,FVector Size,FRotator Rotation)
{
    if (auto** Part=Groups.Find(FName(Group))) (*Part)->AddInstance(FTransform(Rotation,Center,Size/100.f));
}
void ASoullikeRoyalTomb::Beam(const TCHAR* Group,FVector Start,FVector End,float Radius)
{
    const FVector Delta=End-Start;
    const FQuat Rotation=FQuat::FindBetweenNormals(FVector::UpVector,Delta.GetSafeNormal());
    if (auto** Part=Groups.Find(FName(Group)))
        (*Part)->AddInstance(FTransform(Rotation,(Start+End)*.5f,FVector(Radius*2.f/100.f,Radius*2.f/100.f,Delta.Size()/100.f)));
}

void ASoullikeRoyalTomb::BuildGround()
{
    TArray<FVector> V,N;
    TArray<FVector2D> UV;
    TArray<int32> Tri;
    const int32 NX=155,NY=90;
    for(int32 X=0;X<=NX;++X) for(int32 Y=0;Y<=NY;++Y)
    {
        const float PX=-2000.f+X*200.f,PY=-9000.f+Y*200.f;
        V.Add(FVector(PX,PY,GroundHeight(PX,PY)));
        UV.Add(FVector2D(PX/400.f,PY/400.f));
        const float DX=(GroundHeight(PX+5,PY)-GroundHeight(PX-5,PY))/10.f;
        const float DY=(GroundHeight(PX,PY+5)-GroundHeight(PX,PY-5))/10.f;
        N.Add(FVector(-DX,-DY,1).GetSafeNormal());
        if(X<NX && Y<NY)
        {
            const int32 A=X*(NY+1)+Y,B=A+NY+1;
            Tri.Append({A,A+1,B,B,A+1,B+1});
        }
    }
    Terrain->CreateMeshSection_LinearColor(0,V,Tri,N,UV,TArray<FLinearColor>(),TArray<FProcMeshTangent>(),true);
    Terrain->SetMaterial(0,RoyalTomb::Material(TEXT("Grass")));
}

void ASoullikeRoyalTomb::BuildUnderstory()
{
    TArray<FVector> V,N;
    TArray<FVector2D> UV;
    TArray<int32> Tri;
    FRandomStream R(74621);
    for(float X=-900;X<26400;X+=180)for(float Y=-4650;Y<4650;Y+=180)
    {
        const float PX=X+R.FRandRange(-70,70),PY=Y+R.FRandRange(-70,70);
        if(FMath::Abs(PY)<580 || (PX>7500 && PX<11400 && FMath::Abs(PY)<1800))continue;
        if(PX>12100 && PX<16000 && FMath::Abs(PY)<1800)continue;
        if(PX>19400 && FMath::Abs(PY)<2900)continue;
        if(PY<-2800 && PY>-4050 && PX>6500 && PX<17500)continue;
        if(PX>4000 && PX<6200 && PY>1900 && PY<4100)continue;
        if(FMath::Abs(PX-(1700+FMath::Sin(PY*.0007f)*190))<400)continue;
        const FVector Base(PX,PY,GroundHeight(PX,PY)-2);
        for(int32 Blade=0;Blade<4;++Blade)
        {
            const float A=R.FRandRange(0,2*PI),Height=R.FRandRange(16,46),Width=R.FRandRange(3,7);
            const FVector Side(FMath::Cos(A)*Width,FMath::Sin(A)*Width,0);
            const FVector Bend(FMath::Sin(A)*Height*.2f,FMath::Cos(A)*Height*.2f,Height);
            const int32 I=V.Num();
            V.Append({Base-Side,Base+Side,Base+Bend});
            N.Append({FVector::UpVector,FVector::UpVector,FVector::UpVector});
            UV.Append({FVector2D(0,0),FVector2D(1,0),FVector2D(.5,1)});
            Tri.Append({I,I+1,I+2});
        }
    }
    Understory->CreateMeshSection_LinearColor(0,V,Tri,N,UV,TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false);
    Understory->SetMaterial(0,RoyalTomb::Material(TEXT("Understory")));
    Understory->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ASoullikeRoyalTomb::BuildRoof(FVector Base,float HalfLength,float HalfWidth,float Rise,bool bAlongY)
{
    const int32 NU=20,NV=10;
    auto Point=[&](float U,float V)
    {
        const float T=FMath::Abs(V);
        const float L=U*(HalfLength+T*T*90.f);
        const float W=V*HalfWidth;
        const float Z=Rise*FMath::Pow(1.f-T,1.7f)+FMath::Pow(T,8.f)*65.f;
        return Base+(bAlongY?FVector(W,L,Z):FVector(L,W,Z));
    };
    for(int32 Side=-1;Side<=1;Side+=2)
    {
        const int32 Offset=RoofVertices.Num();
        for(int32 U=0;U<=NU;++U) for(int32 V=0;V<=NV;++V)
        {
            const float A=-1.f+2.f*U/NU,B=float(Side)*V/NV;
            RoofVertices.Add(Point(A,B));
            RoofUVs.Add(FVector2D(A*HalfLength/80.f,B*HalfWidth/80.f));
            const FVector DU=Point(A+.001f,B)-Point(A-.001f,B);
            const FVector DV=Point(A,B+.001f)-Point(A,B-.001f);
            FVector Normal=FVector::CrossProduct(DU,DV).GetSafeNormal();
            if(Normal.Z<0) Normal=-Normal;
            RoofNormals.Add(Normal);
            if(U<NU && V<NV)
            {
                const int32 I=Offset+U*(NV+1)+V,J=I+NV+1;
                const bool Reverse=(Side<0)!=bAlongY;
                if(Reverse) RoofTriangles.Append({I,J,I+1,J,J+1,I+1});
                else RoofTriangles.Append({I,I+1,J,J,I+1,J+1});
            }
        }
        for(float U=-1.f;U<=1.001f;U+=80.f/HalfLength)
            for(int32 S=0;S<8;++S)
                Beam(TEXT("Tile"),Point(U,Side*S/8.f)+FVector(0,0,8),Point(U,Side*(S+1)/8.f)+FVector(0,0,8),9.f);
        Beam(TEXT("Pillar"),Point(-1,Side)+FVector(0,0,-18),Point(1,Side)+FVector(0,0,-18),15.f);
    }
    Box(TEXT("Roof"),Base+FVector(0,0,Rise+30),bAlongY?FVector(80,HalfLength*2,65):FVector(HalfLength*2,80,65));
    for(int32 Sign=-1;Sign<=1;Sign+=2)
    {
        const FVector RidgeEnd=Point(Sign,0);
        const FVector Along=bAlongY?FVector(0,Sign,0):FVector(Sign,0,0);
        Beam(TEXT("Tile"),RidgeEnd,RidgeEnd+Along*130+FVector(0,0,100),26);
        Beam(TEXT("Tile"),RidgeEnd+Along*130+FVector(0,0,100),RidgeEnd+Along*170+FVector(0,0,185),21);
    }
}

void ASoullikeRoyalTomb::BuildHall(FVector Base,bool bMainHall)
{
    const float X=Base.X,Y=Base.Y,Z=Base.Z;
    const float W=bMainHall?2900:1200,D=bMainHall?1250:900;
    Box(TEXT("Stone"),Base+FVector(0,0,60),FVector(D,W,120));
    Box(TEXT("DarkStone"),Base+FVector(0,0,130),FVector(D+60,W+60,30));
    Box(TEXT("Wood"),Base+FVector(0,0,160),FVector(D-30,W-30,30));
    const int32 Columns=bMainHall?6:3;
    for(int32 I=0;I<Columns;++I) for(int32 S=-1;S<=1;S+=2)
    {
        const float CY=Y-W*.43f+I*W*.86f/(Columns-1);
        const FVector Foot(X+S*D*.41f,CY,Z+150);
        Ellipsoid(TEXT("StoneRound"),Foot+FVector(0,0,15),FVector(100,100,60));
        Beam(TEXT("Pillar"),Foot+FVector(0,0,40),Foot+FVector(0,0,650),24);
        Box(TEXT("Green"),Foot+FVector(0,0,630),FVector(155,150,55));
        Box(TEXT("Red"),Foot+FVector(0,0,590),FVector(115,105,35));
        Box(TEXT("Gold"),Foot+FVector(0,0,635),FVector(166,160,9));
    }
    Box(TEXT("Green"),Base+FVector(0,0,675),FVector(D+160,W+220,75));
    Box(TEXT("Red"),Base+FVector(0,0,720),FVector(D+190,W+250,25));
    // Open central bay retains the view to the burial mound.
    for(int32 Sign=-1;Sign<=1;Sign+=2)
    {
        Box(TEXT("Wood"),Base+FVector(D*.44f,Sign*W*.30f,380),FVector(24,W*.32f,440));
        for(int32 I=0;I<7;++I)
            Box(TEXT("Gold"),Base+FVector(D*.425f,Sign*W*.30f-W*.14f+I*W*.28f/6.f,400),FVector(26,8,335));
    }
    BuildRoof(Base+FVector(0,0,760),W*.59f,D*.78f,430,bMainHall);
    if(bMainHall)
    {
        // The longitudinal ritual porch forms the characteristic T-shaped plan.
        Box(TEXT("Stone"),Base+FVector(-1020,0,60),FVector(1050,1030,120));
        for(float CX=-1450;CX<-650;CX+=420) for(int32 S=-1;S<=1;S+=2)
            Beam(TEXT("Pillar"),FVector(X+CX,Y+S*410,Z+130),FVector(X+CX,Y+S*410,Z+700),22);
        BuildRoof(Base+FVector(-1020,0,710),720,700,340,false);
    }
    // Shallow walkable stone steps, rather than ladders or an invisible ramp.
    const float Front=X-(bMainHall?1550:D*.5f);
    for(int32 I=0;I<10;++I)
        Box(TEXT("Stone"),FVector(Front-600+I*60,Y,Z+7+I*7),FVector(61,bMainHall?1050.f:700.f,14.f*(I+1)));
    for(int32 I=0;I<10;++I)
        Box(TEXT("Stone"),FVector(X+D*.5f+I*60,Y,Z+70-I*7),FVector(61,800,140.f-I*14));
}

void ASoullikeRoyalTomb::BuildGate(float X,float Y,float Width)
{
    const float Z=GroundHeight(X,Y);
    for(int32 S=-1;S<=1;S+=2)
    {
        Ellipsoid(TEXT("StoneRound"),FVector(X,Y+S*Width*.5f,Z+45),FVector(170,170,90));
        Beam(TEXT("Pillar"),FVector(X,Y+S*Width*.5f,Z+70),FVector(X,Y+S*Width*.5f,Z+900),36);
    }
    Box(TEXT("Red"),FVector(X,Y,Z+720),FVector(75,Width+170,52));
    Box(TEXT("Red"),FVector(X,Y,Z+850),FVector(75,Width+170,45));
    for(float CY=-Width*.47f;CY<Width*.5f;CY+=70)
    {
        Box(TEXT("Red"),FVector(X,Y+CY,Z+870),FVector(24,22,330));
        Box(TEXT("Gold"),FVector(X,Y+CY,Z+1040),FVector(28,28,22),45);
    }
    Ellipsoid(TEXT("StoneRound"),FVector(X-48,Y,Z+815),FVector(30,140,140));
}

void ASoullikeRoyalTomb::BuildLantern(float X,float Y)
{
    const float Z=GroundHeight(X,Y);
    Box(TEXT("DarkStone"),FVector(X,Y,Z+20),FVector(105,105,40));
    Box(TEXT("Stone"),FVector(X,Y,Z+105),FVector(42,42,135));
    Box(TEXT("DarkStone"),FVector(X,Y,Z+192),FVector(115,115,28));
    Ellipsoid(TEXT("Glow"),FVector(X,Y,Z+227),FVector(39,39,60));
    for(int32 S=-1;S<=1;S+=2)for(int32 T=-1;T<=1;T+=2)
        Box(TEXT("DarkStone"),FVector(X+S*38,Y+T*38,Z+230),FVector(18,18,80));
    Box(TEXT("Roof"),FVector(X,Y,Z+280),FVector(135,135,32));
    Ellipsoid(TEXT("StoneRound"),FVector(X,Y,Z+310),FVector(50,50,50));
}

void ASoullikeRoyalTomb::BuildAltar(int32 Index)
{
    const FVector P=RoyalTomb::Altars[Index]+FVector(0,0,GroundHeight(RoyalTomb::Altars[Index].X,RoyalTomb::Altars[Index].Y));
    Box(TEXT("Stone"),P+FVector(0,0,14),FVector(580,500,28));
    for(int32 S=-1;S<=1;S+=2)
    {
        const FVector A=P+FVector(0,S*140,0);
        Beam(TEXT("Pillar"),A+FVector(0,0,28),A+FVector(0,0,300+S*25),38);
        Box(TEXT("Wood"),A+FVector(-24,0,250+S*25),FVector(40,93,105));
        for(int32 Eye=-1;Eye<=1;Eye+=2)
            Ellipsoid(TEXT("Glow"),A+FVector(-49,Eye*24,267+S*25),FVector(10,18,9));
        Box(TEXT("Stone"),A+FVector(-49,0,227+S*25),FVector(8,65,14));
    }
    const FVector Bowl=P+FVector(-150,0,60);
    Ellipsoid(TEXT("StoneRound"),Bowl,FVector(95,95,65));
    Ellipsoid(TEXT("Glow"),Bowl+FVector(0,0,42),FVector(55,55,80));
    Beam(TEXT("Pillar"),P+FVector(50,270,0),P+FVector(50,270,640),11);
    Beam(TEXT("Pillar"),P+FVector(50,270,640),P+FVector(50,420,640),9);
    Ellipsoid(TEXT("StoneRound"),P+FVector(50,400,660),FVector(70,40,35));
}

void ASoullikeRoyalTomb::BuildStoneGuard(float X,float Y,float Yaw,bool bSheep)
{
    const float Z=GroundHeight(X,Y);
    Box(TEXT("DarkStone"),FVector(X,Y,Z+35),FVector(240,180,70),Yaw);
    if(bSheep)
    {
        Ellipsoid(TEXT("StoneRound"),FVector(X,Y,Z+145),FVector(260,135,150),FRotator(0,Yaw,0));
        const FVector F=FRotator(0,Yaw,0).Vector(),R=FRotationMatrix(FRotator(0,Yaw,0)).GetUnitAxis(EAxis::Y);
        const FVector Head=FVector(X,Y,Z+205)+F*115;
        Ellipsoid(TEXT("StoneRound"),Head,FVector(105,100,120),FRotator(0,Yaw,0));
        for(int32 S=-1;S<=1;S+=2)
        {
            FVector Previous=Head+R*S*45;
            for(int32 I=1;I<=9;++I)
            {
                const float A=I*.47f;
                const FVector Next=Head+R*S*(45+FMath::Sin(A)*47)+F*FMath::Sin(A)*30+FVector(0,0,45*(1-FMath::Cos(A)));
                Beam(TEXT("Tile"),Previous,Next,12-I*.65f); Previous=Next;
            }
        }
        for(int32 S=-1;S<=1;S+=2) for(int32 T=-1;T<=1;T+=2)
            Ellipsoid(TEXT("StoneRound"),FVector(X,Y,Z+85)+F*S*85+R*T*45,FVector(45,45,95));
    }
    else
    {
        Ellipsoid(TEXT("StoneRound"),FVector(X,Y,Z+190),FVector(125,115,260));
        Ellipsoid(TEXT("StoneRound"),FVector(X,Y,Z+365),FVector(100,100,115));
        Box(TEXT("Stone"),FVector(X,Y,Z+430),FVector(140,100,35),Yaw);
        Box(TEXT("DarkStone"),FVector(X-55,Y,Z+230),FVector(24,32,240),Yaw);
    }
}

void ASoullikeRoyalTomb::BuildTrees()
{
    Pines->ClearInstances();TreeCount=0;
    const auto* Catalog=GetDefault<USoullikeDemoSettings>()->TreeCatalog.LoadSynchronous();
    const FName Species(TEXT("01_red_pine"));
    const auto* Ref=Catalog?Catalog->Meshes.Find(Species):nullptr;
    const auto* Height=Catalog?Catalog->NativeHeightsCm.Find(Species):nullptr;
    UStaticMesh* Mesh=Ref?Ref->LoadSynchronous():nullptr;
    if(!Mesh || !Height || *Height<=0) {UE_LOG(LogTemp,Error,TEXT("RoyalTomb: imported TreeGen pine missing"));return;}
    Pines->SetStaticMesh(Mesh);
    FRandomStream R(271226);
    for(float X=-1500;X<27500;X+=720) for(float Y=-7500;Y<7800;Y+=730)
    {
        const float PX=X+R.FRandRange(-260,260),PY=Y+R.FRandRange(-240,240);
        if(FMath::Abs(PY)<2300 || (PX>12200 && PX<16000 && FMath::Abs(PY)<3500))continue;
        if(PX>19000 && PX<25800 && FMath::Abs(PY)<5400)continue;
        if(PY<-2750 && PY>-3900 && PX>6500 && PX<17500)continue;
        if(PX>4000 && PX<6200 && PY>1900 && PY<4100)continue;
        const float Scale=R.FRandRange(850.f,1550.f)/ *Height;
        Pines->AddInstance(FTransform(FRotator(R.FRandRange(-3,3),R.FRandRange(0,360),0),FVector(PX,PY,GroundHeight(PX,PY)),FVector(Scale)));
        ++TreeCount;
    }
    // Foreground framing and a readable silhouette on either side of the approach.
    for(const FVector P:TArray<FVector>{{700,-1800,0},{2300,1900,0},{4300,-2000,0},{11600,2200,0},{17700,2100,0}})
        {Pines->AddInstance(FTransform(FRotator(0,R.FRandRange(0,360),0),FVector(P.X,P.Y,GroundHeight(P.X,P.Y)),FVector(1200.f/ *Height)));++TreeCount;}
}

void ASoullikeRoyalTomb::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    if(!IsTemplate())RebuildEnvironment();
}

void ASoullikeRoyalTomb::RebuildEnvironment()
{
    Groups.Reset();
    for(auto Part:InstanceGroups)
    {
        Part->ClearInstances();Groups.Add(Part->GetFName(),Part);
        FString MaterialName=Part->GetName();
        if(MaterialName==TEXT("Pillar"))MaterialName=TEXT("Red");
        if(MaterialName==TEXT("Tile"))MaterialName=TEXT("Roof");
        if(MaterialName==TEXT("StoneRound"))MaterialName=TEXT("Stone");
        if(MaterialName==TEXT("Mound"))MaterialName=TEXT("Grass");
        Part->SetMaterial(0,RoyalTomb::Material(*MaterialName));
    }
    RoofVertices.Reset();RoofTriangles.Reset();RoofUVs.Reset();RoofNormals.Reset();
    BuildGround();
    BuildUnderstory();
    FRandomStream R(83041);
    // Raised paired ritual roads: the spirit path is slightly higher.
    for(float X=2850;X<12300;X+=190)
    {
        for(int32 Lane=0;Lane<2;++Lane)for(int32 J=0;J<2;++J)
        {
            const float Y=Lane==0?-160.f+J*125.f:155.f+J*115.f;
            const float Z=GroundHeight(X,Y)+(Lane==0?27.f:13.f);
            Box(TEXT("Stone"),FVector(X,Y,Z),FVector(186, Lane==0?121.f:111.f,24),R.FRandRange(-.8,.8));
        }
        for(int32 S=-1;S<=1;S+=2)
            Box(TEXT("DarkStone"),FVector(X,S*390,GroundHeight(X,S*390)+15),FVector(186,35,30));
    }
    // Geumcheon watercourse and a broad, railed stone crossing.
    for(float Y=-6500;Y<6700;Y+=180)
        Box(TEXT("Water"),FVector(1700+FMath::Sin(Y*.0007f)*190,Y,-60),FVector(285,190,12));
    Box(TEXT("Stone"),FVector(1700,0,-20),FVector(950,970,120));
    for(int32 S=-1;S<=1;S+=2)
    {
        for(float X=1300;X<=2100;X+=200)
            Box(TEXT("Stone"),FVector(X,S*465,100),FVector(70,70,180));
        Box(TEXT("DarkStone"),FVector(1700,S*465,165),FVector(930,60,50));
    }
    BuildGate(2900,0,1120);
    // Stone court in front of the first guardian, bordered without invisible walls.
    for(float X=7800;X<10700;X+=300)for(float Y=-1500;Y<1650;Y+=300)
        Box(TEXT("Stone"),FVector(X,Y,GroundHeight(X,Y)+9),FVector(294,294,18),R.FRandRange(-.5,.5));
    BuildHall(FVector(14500,0,GroundHeight(14500,0)),true);
    BuildHall(FVector(5200,3000,GroundHeight(5200,3000)),false);
    BuildHall(FVector(16400,-3000,GroundHeight(16400,-3000)),false);
    // Upper court and the round burial mound, with the traditional three-sided wall.
    const float TombZ=GroundHeight(23200,0);
    Ellipsoid(TEXT("Mound"),FVector(23500,0,TombZ+40),FVector(3400,3300,2000));
    for(int32 I=0;I<36;++I)
    {
        const float A=2*PI*I/36.f;
        Box(TEXT("Stone"),FVector(23500+FMath::Cos(A)*1570,FMath::Sin(A)*1520,TombZ+100),FVector(265,100,200),FMath::RadiansToDegrees(A)+90);
    }
    for(int32 I=0;I<44;++I)
    {
        const float A=FMath::DegreesToRadians(-104.f+208.f*I/43.f);
        const float X=23100+FMath::Cos(A)*4100,Y=FMath::Sin(A)*4300,Z=GroundHeight(X,Y);
        Box(TEXT("DarkStone"),FVector(X,Y,Z+160),FVector(450,110,320),FMath::RadiansToDegrees(A)+90);
        Box(TEXT("Roof"),FVector(X,Y,Z+335),FVector(465,170,40),FMath::RadiansToDegrees(A)+90);
    }
    Box(TEXT("Stone"),FVector(21750,0,GroundHeight(21750,0)+95),FVector(250,560,190));
    for(int32 S=-1;S<=1;S+=2)
    {
        BuildStoneGuard(20100,S*1650,S>0? -90:90,false);
        BuildStoneGuard(22000,S*2050,S>0? -90:90,false);
        BuildStoneGuard(23600,S*2300,180,true);
        BuildStoneGuard(24800,S*1900,180,true);
    }
    // Visible perimeter walls and wooded banks provide real physical boundaries.
    for(float X=-1400;X<26000;X+=390)for(int32 S=-1;S<=1;S+=2)
    {
        const float Y=S*(4950+FMath::Sin(X*.0005f)*200),Z=GroundHeight(X,Y);
        Box(TEXT("DarkStone"),FVector(X,Y,Z+135),FVector(395,100,270));
        Box(TEXT("Roof"),FVector(X,Y,Z+285),FVector(420,145,38));
    }
    for(float Y=-4950;Y<5000;Y+=390)
        Box(TEXT("Rock"),FVector(-1550,Y,GroundHeight(-1550,Y)+240),FVector(600,490,680));
    // Cross wall separates the boss arena from the ceremonial hall.
    for(float Y=-4800;Y<4900;Y+=260)
    {
        if(FMath::Abs(Y)<500 || FMath::Abs(Y+3400)<480)continue;
        const float Z=GroundHeight(11200,Y);
        Box(TEXT("DarkStone"),FVector(11200,Y,Z+190),FVector(130,270,380));
        Box(TEXT("Roof"),FVector(11200,Y,Z+395),FVector(210,285,45));
    }
    BuildGate(11200,0,1000);
    for(float X=7000;X<17000;X+=230)
        Box(TEXT("Stone"),FVector(X,-3400,GroundHeight(X,-3400)+12),FVector(226,450,24));
    for(float Y=-3300;Y<-700;Y+=230)
    {
        Box(TEXT("Stone"),FVector(7000,Y,GroundHeight(7000,Y)+10),FVector(450,226,20));
        Box(TEXT("Stone"),FVector(17000,Y,GroundHeight(17000,Y)+10),FVector(450,226,20));
    }
    auto ConfigureGate=[&](UStaticMeshComponent* Gate,FVector Center,FVector Scale)
    {
        Gate->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube")));
        Gate->SetMaterial(0,RoyalTomb::Material(TEXT("Wood")));
        Gate->SetRelativeLocation(Center);Gate->SetRelativeScale3D(Scale/100.f);
        Gate->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    };
    ConfigureGate(DogGate,FVector(11200,0,GroundHeight(11200,0)+240),FVector(100,1000,480));
    ConfigureGate(ShortcutGate,FVector(11200,-3400,GroundHeight(11200,-3400)+220),FVector(100,920,440));
    for(int32 I=0;I<3;++I)BuildAltar(I);
    for(float X=3500;X<22500;X+=1800)for(int32 S=-1;S<=1;S+=2)BuildLantern(X,S*(X<12300?620:1050));
    // Mossy rocks have irregular proportions; all stay outside the main passage.
    for(int32 I=0;I<145;++I)
    {
        const float X=R.FRandRange(-500,26500),Y=R.FRandRange(-4650,4650);
        if(FMath::Abs(Y)<2100 || (X>19000 && FMath::Abs(Y)<3600) || (Y<-2800 && Y>-4000))continue;
        Ellipsoid(TEXT("Rock"),FVector(X,Y,GroundHeight(X,Y)+40),FVector(R.FRandRange(140,450),R.FRandRange(160,420),R.FRandRange(130,370)),FRotator(R.FRandRange(-20,20),R.FRandRange(0,360),0));
    }
    Roofs->CreateMeshSection_LinearColor(0,RoofVertices,RoofTriangles,RoofNormals,RoofUVs,TArray<FLinearColor>(),TArray<FProcMeshTangent>(),true);
    Roofs->SetMaterial(0,RoyalTomb::Material(TEXT("Roof")));
    BuildTrees();
    StoneInstanceCount=Groups[TEXT("Stone")]->GetInstanceCount();
}

void ASoullikeRoyalTomb::BeginPlay()
{
    Super::BeginPlay();
    if(Terrain->GetNumSections()==0)RebuildEnvironment();
    for(TActorIterator<ASoullikeDogBoss> It(GetWorld());It;++It){Dog=*It;break;}
    UE_LOG(LogTemp,Display,TEXT("RoyalTomb: environment ready, %d pines, %d stone instances; upper court is a map preview, not a completed sheep encounter."),TreeCount,StoneInstanceCount);
}

FVector ASoullikeRoyalTomb::CheckpointLocation(int32 Index) const
{
    if(Index<=0)return FVector(650,-180,GroundHeight(650,-180)+100);
    const FVector P=RoyalTomb::Altars[FMath::Clamp(Index,0,2)]+FVector(240,300,0);
    return FVector(P.X,P.Y,GroundHeight(P.X,P.Y)+100);
}
bool ASoullikeRoyalTomb::UseCheckpoint(ASoullikeDemoCharacter* Player)
{
    if(!Player)return false;
    for(int32 I=0;I<3;++I)
    {
        const FVector P=RoyalTomb::Altars[I]+FVector(0,0,GroundHeight(RoyalTomb::Altars[I].X,RoyalTomb::Altars[I].Y));
        if(FVector::Dist2D(Player->GetActorLocation(),P)<420)
        {
            ActiveCheckpoint=I;Player->SetCheckpoint(CheckpointLocation(I));Player->Rest();
            UE_LOG(LogTemp,Display,TEXT("RoyalTomb: checkpoint %d activated"),I);return true;
        }
    }
    return false;
}
bool ASoullikeRoyalTomb::UseShortcut(ASoullikeDemoCharacter* Player)
{
    if(!Player || bShortcutOpen)return false;
    if(FVector::Dist2D(Player->GetActorLocation(),ShortcutGate->GetComponentLocation())<450 && Player->GetActorLocation().X>11280)
        {bShortcutOpen=true;return true;}
    return false;
}
void ASoullikeRoyalTomb::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    if(IsValid(Dog) && Dog->IsDefeated())bDogGateOpen=true;
    GateLift=FMath::FInterpConstantTo(GateLift,bDogGateOpen?1050.f:0.f,DeltaTime,450.f);
    ShortcutLift=FMath::FInterpConstantTo(ShortcutLift,bShortcutOpen?900.f:0.f,DeltaTime,450.f);
    DogGate->SetRelativeLocation(FVector(11200,0,GroundHeight(11200,0)+240+GateLift));
    ShortcutGate->SetRelativeLocation(FVector(11200,-3400,GroundHeight(11200,-3400)+220+ShortcutLift));
    DogGate->SetCollisionEnabled(bDogGateOpen?ECollisionEnabled::NoCollision:ECollisionEnabled::QueryAndPhysics);
    ShortcutGate->SetCollisionEnabled(bShortcutOpen?ECollisionEnabled::NoCollision:ECollisionEnabled::QueryAndPhysics);
    if(auto* P=UGameplayStatics::GetPlayerPawn(this,0))if(P->GetActorLocation().X>19700)bUpperCourtReached=true;
}
FString ASoullikeRoyalTomb::GetAreaLabel() const
{
    const auto* P=UGameplayStatics::GetPlayerPawn(this,0);const float X=P?P->GetActorLocation().X:0;
    if(X<2400)return TEXT("WANGNEUNG  /  Pine approach");
    if(X<6500)return TEXT("HONGSALMUN  /  The red gate");
    if(X<11300)return TEXT("CHAMDO  /  Guardian courtyard");
    if(X<16600)return TEXT("JEONGJAGAK  /  Hall of rites");
    if(X<19600)return TEXT("NEUNGCHIM  /  The ascent");
    return TEXT("GOKJANG  /  Upper tomb court");
}
FString ASoullikeRoyalTomb::GetObjective() const
{
    const auto* P=UGameplayStatics::GetPlayerPawn(this,0);if(!P)return FString();
    const float X=P->GetActorLocation().X,Y=P->GetActorLocation().Y;
    for(int32 I=0;I<3;++I)if(FVector::Dist2D(P->GetActorLocation(),RoyalTomb::Altars[I])<420)
        return FString::Printf(TEXT("E  Rest at jangseung  |  Checkpoint %d / 3"),I+1);
    if(FMath::Abs(X-11200)<500 && FMath::Abs(Y+3400)<500 && !bShortcutOpen)
        return X>11280?TEXT("E  Lift the inner shortcut bar"):TEXT("The shortcut is barred from the other side");
    if(X<2500)return TEXT("Cross the stream. Find the red gate beyond the pines.");
    if(!bDogGateOpen && X<11500)return TEXT("Follow the paired stone road. Defeat its guardian to open the inner gate.");
    if(X<16600)return TEXT("Cross the hall of rites. The burial mound waits above.");
    if(X<19700)return TEXT("Register the upper jangseung before ascending to the tomb.");
    return TEXT("The sheep's court  |  End of the current map route");
}
