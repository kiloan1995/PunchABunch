// Copyright Punch A Bunch.
#include "FX/PABVisuals.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace PABVisuals
{
	const FName GeneratedTag(TEXT("PABGen"));

	static const TCHAR* ToonPath = TEXT("/Game/PAB/Materials/M_PABToon.M_PABToon");
	static const TCHAR* GlowPath = TEXT("/Game/PAB/Materials/M_PABGlow.M_PABGlow");
	static const TCHAR* FallbackPath = TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial");

	static UMaterialInterface* LoadMaterialQuiet(const TCHAR* Path)
	{
		// Avoid log spam when the generated content does not exist yet.
		if (UMaterialInterface* Found = FindObject<UMaterialInterface>(nullptr, Path))
		{
			return Found;
		}
		return LoadObject<UMaterialInterface>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	}

	UStaticMesh* GetShape(EPABShape Shape)
	{
		const TCHAR* Path = nullptr;
		switch (Shape)
		{
		case EPABShape::Sphere:   Path = TEXT("/Engine/BasicShapes/Sphere.Sphere"); break;
		case EPABShape::Cylinder: Path = TEXT("/Engine/BasicShapes/Cylinder.Cylinder"); break;
		case EPABShape::Cone:     Path = TEXT("/Engine/BasicShapes/Cone.Cone"); break;
		case EPABShape::Cube:     Path = TEXT("/Engine/BasicShapes/Cube.Cube"); break;
		}
		return LoadObject<UStaticMesh>(nullptr, Path);
	}

	UMaterialInterface* GetToonMaterial()
	{
		UMaterialInterface* M = LoadMaterialQuiet(ToonPath);
		return M ? M : LoadMaterialQuiet(FallbackPath);
	}

	UMaterialInterface* GetGlowMaterial()
	{
		UMaterialInterface* M = LoadMaterialQuiet(GlowPath);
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
