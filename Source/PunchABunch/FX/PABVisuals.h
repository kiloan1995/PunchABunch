// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"

class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class USceneComponent;
class AActor;

enum class EPABShape : uint8
{
	Sphere,
	Cylinder,
	Cone,
	Cube
};

/**
 * Helpers that build the rounded, toy-like blockout look from engine basic shapes.
 * Materials: uses /Game/PAB/Materials/M_PABToon and M_PABGlow if they exist (created by
 * Scripts/Content/make_content.py) and falls back to the engine basic shape material.
 */
namespace PABVisuals
{
	PUNCHABUNCH_API UStaticMesh* GetShape(EPABShape Shape);
	PUNCHABUNCH_API UMaterialInterface* GetToonMaterial();
	PUNCHABUNCH_API UMaterialInterface* GetGlowMaterial();

	/** Lit, saturated surface. Emissive > 0 adds a self glow. */
	PUNCHABUNCH_API UMaterialInstanceDynamic* MakeToon(UObject* Outer, const FLinearColor& Color, float Emissive = 0.f);
	/** Unlit glowing surface for magic/fire/lights. */
	PUNCHABUNCH_API UMaterialInstanceDynamic* MakeGlow(UObject* Outer, const FLinearColor& Color, float Strength = 6.f);

	PUNCHABUNCH_API void SetColor(UMaterialInstanceDynamic* MID, const FLinearColor& Color, float Emissive = -1.f);

	/** Create & register a static mesh part at runtime / in OnConstruction (tagged "PABGen"). */
	PUNCHABUNCH_API UStaticMeshComponent* AddPart(AActor* Owner, USceneComponent* Parent, EPABShape Shape,
		const FVector& Location, const FRotator& Rotation, const FVector& Scale, UMaterialInterface* Material, bool bCollide = false);

	/** Destroy all components previously generated with the "PABGen" tag. */
	PUNCHABUNCH_API void ClearGenerated(AActor* Owner);

	/** Configure a constructor-created mesh component (no collision, no shadow by default off). */
	PUNCHABUNCH_API void SetupPart(UStaticMeshComponent* Comp, EPABShape Shape, const FVector& Location, const FRotator& Rotation, const FVector& Scale);

	extern PUNCHABUNCH_API const FName GeneratedTag;
}
