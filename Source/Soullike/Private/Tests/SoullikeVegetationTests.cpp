#include "Misc/AutomationTest.h"
#include "SoullikeDemoSettings.h"
#include "SoullikeTreeCatalog.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "PhysicsEngine/BodySetup.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSoullikeTreeCatalogTest,"Soullike.Native.Vegetation.CatalogAssets",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FSoullikeTreeCatalogTest::RunTest(const FString& Parameters)
{
    const auto* Catalog = GetDefault<USoullikeDemoSettings>()->TreeCatalog.LoadSynchronous();
    if (!TestNotNull(TEXT("Imported native TreeGen catalog"),Catalog)) return false;
    TestTrue(TEXT("Source version recorded"),!Catalog->SourceCommit.IsEmpty());
    TestTrue(TEXT("Catalog contains selected species"),Catalog->Meshes.Num()>0);
    TestEqual(TEXT("Every mesh has an authored height"),Catalog->Meshes.Num(),Catalog->NativeHeightsCm.Num());
    TestTrue(TEXT("Arena species is in the catalog"),Catalog->Meshes.Contains(GetDefault<USoullikeDemoSettings>()->ArenaTreeSpecies));
    for (const auto& Entry : Catalog->Meshes)
    {
        UStaticMesh* Mesh = Entry.Value.LoadSynchronous();
        if (!TestNotNull(*Entry.Key.ToString(),Mesh)) continue;
        TestTrue(TEXT("Generated asset path"),Mesh->GetPathName().StartsWith(TEXT("/Game/Vegetation/TreeGen/")));
        TestEqual(TEXT("Three generated LODs"),Mesh->GetNumLODs(),3);
        TestTrue(TEXT("Tree has geometry"),Mesh->GetNumTriangles(0)>0);
        TestTrue(TEXT("Far LOD does not add triangles"),Mesh->GetNumTriangles(2)<=Mesh->GetNumTriangles(0));
        const auto* Height = Catalog->NativeHeightsCm.Find(Entry.Key);
        TestTrue(TEXT("Finite positive height"),Height && FMath::IsFinite(*Height) && *Height>0);
        TestTrue(TEXT("Bark and foliage material slots"),Mesh->GetStaticMaterials().Num()>=2);
        for (const auto& Slot : Mesh->GetStaticMaterials())
        {
            TestNotNull(TEXT("Generated material saved"),Slot.MaterialInterface.Get());
            if (Slot.MaterialSlotName==TEXT("leaf") && Slot.MaterialInterface)
                TestTrue(TEXT("Foliage renders both sides"),Slot.MaterialInterface->IsTwoSided());
        }
        const auto* Body = Mesh->GetBodySetup();
        if (TestNotNull(TEXT("Imported collision"),Body))
        {
            TestTrue(TEXT("Trunk capsule collision exists"),Body->AggGeom.SphylElems.Num()>0);
            TestEqual(TEXT("Leaf cards never become triangle collision"),Body->CollisionTraceFlag,CTF_UseSimpleAsComplex);
        }
    }
    return true;
}
#endif
