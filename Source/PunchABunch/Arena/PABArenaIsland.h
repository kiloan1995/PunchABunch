// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/PABTypes.h"
#include "PABArenaIsland.generated.h"

class UInstancedStaticMeshComponent;
class UPointLightComponent;
class UPABParticles;

USTRUCT(BlueprintType)
struct FPABHole
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector2D Center = FVector2D::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Radius = 250.f;
};

/**
 * The floating arena: an elliptical island of rounded hex tiles (the only thing that counts as
 * "inside" for the out-of-bounds check), optional holes, sudden-death crumbling of the rim and
 * themed decor (flowers & lamps by day, lanterns, braziers, clocktower & fireflies at night).
 */
UCLASS()
class PUNCHABUNCH_API APABArenaIsland : public AActor
{
	GENERATED_BODY()

public:
	APABArenaIsland();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena") FString ArenaName = TEXT("Sunflower Greenhouse");
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena") EPABArenaTheme Theme = EPABArenaTheme::Greenhouse;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena") float RadiusX = 2000.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena") float RadiusY = 1500.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena") float TileSize = 190.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena") TArray<FPABHole> Holes;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena") int32 Seed = 7;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena") bool bBuildDecor = true;
	/** Candela intensity for lanterns / braziers. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena") float LampIntensity = 60.f;

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Server: 0 = intact, 1 = everything gone. Rim tiles go first. */
	void SetCrumble(float Alpha);

private:
	void Build();
	void BuildTiles();
	void BuildGreenhouseDecor();
	void BuildClocktowerDecor();
	void BuildCommonDecor();
	void AddLamp(const FVector& Location, const FLinearColor& Color, float Height, bool bBrazier);
	FVector EllipsePoint(float AngleRad, float Scale, float Z = 0.f) const;
	bool IsInHole(const FVector2D& P, float Margin = 0.f) const;

	UFUNCTION() void OnRep_Crumble();
	void ApplyCrumble();

	UPROPERTY(ReplicatedUsing = OnRep_Crumble) float CrumbleAlpha = 0.f;

	UPROPERTY(Transient) TArray<TObjectPtr<UInstancedStaticMeshComponent>> TileMeshes;
	UPROPERTY(Transient) TArray<TObjectPtr<UPointLightComponent>> FlickerLights;

	struct FTile
	{
		FTransform Transform;
		float NormDist = 0.f;
		int32 Mesh = 0;
		int32 Instance = 0;
		bool bCrumbled = false;
	};
	TArray<FTile> Tiles;
	TArray<float> FlickerBase;
	bool bBuiltAtRuntime = false;
};
