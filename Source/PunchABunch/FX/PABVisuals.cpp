// Copyright Punch A Bunch.
#include "FX/PABVisuals.h"

#include "Components/StaticMeshComponent.h"
#include "Core/PABAssets.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace PABVisuals
{
	const FName GeneratedTag(TEXT("PABGen"));

	UStaticMesh* GetShape(EPABShape Shape)
	{
		const UPABAssetLibrary* Assets = UPABAssetSubsystem::Get();
		if (!Assets)
		{
			return nullptr;
		}
		switch (Shape)
		{
		case EPABShape::Sphere:   return Assets->SphereMesh;
		case EPABShape::Cylinder: return Assets->CylinderMesh;
		case EPABShape::Cone:     return Assets->ConeMesh;
		case EPABShape::Cube:     return Assets->CubeMesh;
		}
		return nullptr;
	}

	UMaterialInterface* GetToonMaterial()
	{
		const UPABAssetLibrary* Assets = UPABAssetSubsystem::Get();
		UMaterialInterface* M = Assets ? Assets->ToonMaterial.Get() : nullptr;
		return M ? M : UMaterial::GetDefaultMaterial(MD_Surface);
	}

	UMaterialInterface* GetGlowMaterial()
	{
		const UPABAssetLibrary* Assets = UPABAssetSubsystem::Get();
		UMaterialInterface* M = Assets ? Assets->GlowMaterial.Get() : nullptr;
		return M ? M : GetToonMaterial();
	}

	void SetColor(UMaterialInstanceDynamic* MID, const FLinearColor& Color, float Emissive)
	{
		if (!MID)
		{
			return;
		}
		MID->SetVectorParameterValue(TEXT("Color"), Color);
		if (Emissive >= 0.f)
		{
			MID->SetScalarParameterValue(TEXT("Emissive"), Emissive);
		}
	}

	UMaterialInstanceDynamic* MakeToon(UObject* Outer, const FLinearColor& Color, float Emissive)
	{
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(GetToonMaterial(), Outer);
		SetColor(MID, Color, Emissive);
		return MID;
	}

	UMaterialInstanceDynamic* MakeGlow(UObject* Outer, const FLinearColor& Color, float Strength)
	{
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(GetGlowMaterial(), Outer);
		SetColor(MID, Color, Strength);
		return MID;
	}

	void SetupPart(UStaticMeshComponent* Comp, EPABShape Shape, const FVector& Location, const FRotator& Rotation, const FVector& Scale)
	{
		Comp->SetStaticMesh(GetShape(Shape));
		Comp->SetRelativeLocation(Location);
		Comp->SetRelativeRotation(Rotation);
		Comp->SetRelativeScale3D(Scale);
		Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Comp->SetGenerateOverlapEvents(false);
		Comp->SetCanEverAffectNavigation(false);
	}

	UStaticMeshComponent* AddPart(AActor* Owner, USceneComponent* Parent, EPABShape Shape,
		const FVector& Location, const FRotator& Rotation, const FVector& Scale, UMaterialInterface* Material, bool bCollide)
	{
		UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(Owner);
		Comp->CreationMethod = EComponentCreationMethod::UserConstructionScript;
		Comp->ComponentTags.Add(GeneratedTag);
		SetupPart(Comp, Shape, Location, Rotation, Scale);
		if (bCollide)
		{
			Comp->SetCollisionProfileName(TEXT("BlockAllDynamic"));
		}
		if (Material)
		{
			Comp->SetMaterial(0, Material);
		}
		Comp->SetupAttachment(Parent ? Parent : Owner->GetRootComponent());
		Comp->RegisterComponent();
		Owner->AddInstanceComponent(Comp);
		return Comp;
	}

	void ClearGenerated(AActor* Owner)
	{
		TArray<UActorComponent*> Comps;
		Owner->GetComponents(Comps);
		for (UActorComponent* C : Comps)
		{
			if (C && C->ComponentHasTag(GeneratedTag))
			{
				C->DestroyComponent();
			}
		}
	}
}
