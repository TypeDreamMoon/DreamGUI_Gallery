#include "GallerySpatialBench.h"

#if WITH_EDITOR

#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StaticMesh.h"
#include "GalleryRelicMesh.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescription.h"
#include "Misc/PackageName.h"
#include "PhysicsEngine/BodySetup.h"
#include "ProceduralMeshConversion.h"
#include "UObject/Package.h"

UStaticMesh* AGallerySpatialBench::CreateVesperSample()
{
	const TCHAR* PackagePath=TEXT("/Game/Gallery/Designer/SM_Vesper");
	if (FPackageName::DoesPackageExist(PackagePath) || FindPackage(nullptr,PackagePath)) return nullptr;
	auto* Finish=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Gallery/Designer/MI_Pearl.MI_Pearl"));
	if (!Finish) return nullptr;
	// Build a single material section with the original UV masks and vertex colour.
	GalleryStudio::FSurface Surface;
	for (int32 I=0; I<GalleryRelic::PartCount; ++I)
		GalleryRelic::Build(Surface,GalleryRelic::EPart(I),0);
	auto* Source=NewObject<UProceduralMeshComponent>(GetTransientPackage(),NAME_None,RF_Transient);
	Source->SetMaterial(0,Finish);
	Source->SetProcMeshSection(0,Surface.Data);
	FMeshDescription Data=BuildMeshDescription(Source);
	if (!Data.Triangles().Num()) return nullptr;
	auto* Package=CreatePackage(PackagePath);
	auto* Asset=NewObject<UStaticMesh>(Package,TEXT("SM_Vesper"),RF_Public|RF_Standalone|RF_Transactional);
	Asset->InitResources();
	Asset->SetLightingGuid();
	Asset->bAllowCPUAccess=true;
	auto& Options=Asset->AddSourceModel().BuildSettings;
	Options.bGenerateLightmapUVs=false;
	Options.bRecomputeNormals=false;
	Options.bRecomputeTangents=false;
	Options.bUseFullPrecisionUVs=true;
	Asset->GetStaticMaterials().Emplace(Finish);
	Asset->CreateMeshDescription(0,MoveTemp(Data));
	Asset->CommitMeshDescription(0);
	Asset->CreateBodySetup();
	Asset->GetBodySetup()->CollisionTraceFlag=CTF_UseComplexAsSimple;
	Asset->SetImportVersion(EImportStaticMeshVersion::LastVersion);
	Asset->Build(false);
	Asset->PostEditChange();
	FAssetRegistryModule::AssetCreated(Asset);
	Package->MarkPackageDirty();
	return Asset;
}

#endif
