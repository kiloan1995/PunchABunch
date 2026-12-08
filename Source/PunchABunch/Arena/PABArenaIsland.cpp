// Copyright Punch A Bunch.
#include "Arena/PABArenaIsland.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "FX/PABBurstActor.h"
#include "FX/PABParticles.h"
#include "FX/PABVisuals.h"
#include "Net/UnrealNetwork.h"

APABArenaIsland::APABArenaIsland()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(4.f);
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void APABArenaIsland::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APABArenaIsland, CrumbleAlpha);
}

void APABArenaIsland::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (!GetWorld() || !GetWorld()->IsGameWorld())
	{
		Build(); // editor preview
	}
}

void APABArenaIsland::BeginPlay()
{
	Super::BeginPlay();
	if (!bBuiltAtRuntime)
	{
		Build();
	}
	ApplyCrumble();
}

FVector APABArenaIsland::EllipsePoint(float AngleRad, float Scale, float Z) const
{
	return FVector(FMath::Cos(AngleRad) * RadiusX * Scale, FMath::Sin(AngleRad) * RadiusY * Scale, Z);
}

bool APABArenaIsland::IsInHole(const FVector2D& P, float Margin) const
{
	for (const FPABHole& Hole : Holes)
	{
		if (FVector2D::Distance(P, Hole.Center) < Hole.Radius + Margin)
		{
			return true;
		}
	}
	return false;
}

void APABArenaIsland::Build()
{
	PABVisuals::ClearGenerated(this);
	TileMeshes.Reset();
	FlickerLights.Reset();
	FlickerBase.Reset();
	Tiles.Reset();
	if (GetWorld() && GetWorld()->IsGameWorld())
	{
		bBuiltAtRuntime = true;
	}

	BuildTiles();
	if (bBuildDecor)
	{
		BuildCommonDecor();
		if (Theme == EPABArenaTheme::Greenhouse)
		{
			BuildGreenhouseDecor();
		}
		else
		{
			BuildClocktowerDecor();
		}
	}
}

void APABArenaIsland::BuildTiles()
{
	FRandomStream Rng(Seed);
	const bool bDay = Theme == EPABArenaTheme::Greenhouse;
	const FLinearColor Shades[3] = {
		bDay ? FLinearColor(0.25f, 0.75f, 0.12f) : FLinearColor(0.22f, 0.2f, 0.5f),
		bDay ? FLinearColor(0.35f, 0.85f, 0.18f) : FLinearColor(0.3f, 0.26f, 0.62f),
		bDay ? FLinearColor(0.85f, 0.75f, 0.55f) : FLinearColor(0.42f, 0.32f, 0.55f),
	};

	for (int32 i = 0; i < 3; ++i)
	{
		UInstancedStaticMeshComponent* ISM = NewObject<UInstancedStaticMeshComponent>(this);
		ISM->CreationMethod = EComponentCreationMethod::UserConstructionScript;
		ISM->ComponentTags.Add(PABVisuals::GeneratedTag);
		ISM->SetStaticMesh(PABVisuals::GetShape(EPABShape::Cylinder));
		ISM->SetMaterial(0, PABVisuals::MakeToon(this, Shades[i]));
		ISM->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		ISM->SetCollisionObjectType(ECC_WorldStatic);
		ISM->SetCollisionResponseToAllChannels(ECR_Ignore);
		ISM->SetCollisionResponseToChannel(ECC_ArenaFloor, ECR_Block);
		ISM->SetCanEverAffectNavigation(false);
		ISM->SetupAttachment(RootComponent);
		ISM->RegisterComponent();
		AddInstanceComponent(ISM);
		TileMeshes.Add(ISM);
	}

	const float RowStep = TileSize * 0.866f;
	const int32 Rows = FMath::CeilToInt(RadiusY / RowStep) + 1;
	const int32 Cols = FMath::CeilToInt(RadiusX / TileSize) + 1;
	for (int32 r = -Rows; r <= Rows; ++r)
	{
		for (int32 c = -Cols; c <= Cols; ++c)
		{
			const FVector2D P(c * TileSize + ((r & 1) ? TileSize * 0.5f : 0.f), r * RowStep);
			const float Norm = FMath::Sqrt(FMath::Square(P.X / RadiusX) + FMath::Square(P.Y / RadiusY));
			if (Norm > 1.f || IsInHole(P))
			{
				continue;
			}
			FTile Tile;
			// Grassy tiles mostly; sandy cobbles toward the rim (day) / lighter slate patches (night).
			const float Pick = Rng.FRand();
			Tile.Mesh = Norm > 0.85f ? (Pick < 0.6f ? 2 : 0) : (Pick < 0.45f ? 0 : (Pick < 0.9f ? 1 : 2));
			const float Height = 300.f;
			// 3-color the hex grid so overlapping neighbours never share a top height (no z-fighting,
			// and a cute cobbled terrace look).
			const int32 Q = c - (r - (r & 1)) / 2;
			const int32 Terrace = ((Q - r) % 3 + 3) % 3;
			const float TopJitter = Terrace * 5.f - 10.f;
			const float Scale = TileSize * 1.2f / 100.f;
			Tile.Transform = FTransform(FRotator(0.f, Rng.FRandRange(0.f, 60.f), 0.f), FVector(P.X, P.Y, -Height * 0.5f + TopJitter), FVector(Scale, Scale, Height / 100.f));
			Tile.NormDist = Norm + Rng.FRandRange(-0.03f, 0.03f);
			Tile.Instance = TileMeshes[Tile.Mesh]->AddInstance(Tile.Transform, false);
			Tiles.Add(Tile);
		}
	}

	// Rocky underside – the island floats.
	PABVisuals::AddPart(this, RootComponent, EPABShape::Cone, FVector(0, 0, -1050.f), FRotator(180.f, 0.f, 0.f),
		FVector(RadiusX * 1.9f / 100.f, RadiusY * 1.9f / 100.f, 15.f),
		PABVisuals::MakeToon(this, bDay ? FLinearColor(0.45f, 0.28f, 0.15f) : FLinearColor(0.15f, 0.12f, 0.25f)));

	// Holes: glowing rims and a deep magical void.
	for (const FPABHole& Hole : Holes)
	{
		const int32 Beads = FMath::Max(12, FMath::RoundToInt(Hole.Radius / 22.f));
		UMaterialInterface* RimMat = PABVisuals::MakeGlow(this, FLinearColor(0.7f, 0.3f, 1.f), 6.f);
		for (int32 b = 0; b < Beads; ++b)
		{
			const float A = 2.f * PI * b / Beads;
			const FVector Loc(Hole.Center.X + FMath::Cos(A) * Hole.Radius * 0.92f, Hole.Center.Y + FMath::Sin(A) * Hole.Radius * 0.92f, 6.f);
			PABVisuals::AddPart(this, RootComponent, EPABShape::Sphere, Loc, FRotator::ZeroRotator, FVector(0.16f), RimMat);
		}
		PABVisuals::AddPart(this, RootComponent, EPABShape::Cylinder, FVector(Hole.Center.X, Hole.Center.Y, -420.f), FRotator::ZeroRotator,
			FVector(Hole.Radius * 2.f / 100.f, Hole.Radius * 2.f / 100.f, 0.1f), PABVisuals::MakeGlow(this, FLinearColor(0.12f, 0.02f, 0.25f), 1.5f));
	}
}

void APABArenaIsland::AddLamp(const FVector& Location, const FLinearColor& Color, float Height, bool bBrazier)
{
	const bool bInGame = GetWorld() && GetWorld()->IsGameWorld();
	UMaterialInterface* Metal = PABVisuals::MakeToon(this, FLinearColor(0.12f, 0.1f, 0.12f));
	if (bBrazier)
	{
		PABVisuals::AddPart(this, RootComponent, EPABShape::Cylinder, Location + FVector(0, 0, Height * 0.5f), FRotator::ZeroRotator, FVector(0.25f, 0.25f, Height / 100.f), Metal);
		PABVisuals::AddPart(this, RootComponent, EPABShape::Sphere, Location + FVector(0, 0, Height + 10.f), FRotator::ZeroRotator, FVector(1.1f, 1.1f, 0.5f), Metal);
		PABVisuals::AddPart(this, RootComponent, EPABShape::Sphere, Location + FVector(0, 0, Height + 30.f), FRotator::ZeroRotator, FVector(0.6f, 0.6f, 0.35f), PABVisuals::MakeGlow(this, FLinearColor(1.f, 0.35f, 0.05f), 12.f));
		if (bInGame)
		{
			UPABParticles* Flame = NewObject<UPABParticles>(this);
			Flame->ComponentTags.Add(PABVisuals::GeneratedTag);
			Flame->Color = FLinearColor(1.f, 0.45f, 0.08f);
			Flame->GlowStrength = 14.f;
			Flame->Velocity = FVector(0, 0, 160);
			Flame->VelocitySpread = 35.f;
			Flame->Extent = FVector(28, 28, 4);
			Flame->Lifetime = 0.7f;
			Flame->SpawnRate = 40.f;
			Flame->MaxParticles = 40;
			Flame->Size = 30.f;
			Flame->SetupAttachment(RootComponent);
			Flame->SetRelativeLocation(Location + FVector(0, 0, Height + 40.f));
			Flame->RegisterComponent();
			UPABParticles* Embers = NewObject<UPABParticles>(this);
			Embers->ComponentTags.Add(PABVisuals::GeneratedTag);
			Embers->Color = FLinearColor(1.f, 0.8f, 0.2f);
			Embers->Velocity = FVector(0, 0, 260);
			Embers->VelocitySpread = 60.f;
			Embers->Extent = FVector(20, 20, 4);
			Embers->Lifetime = 1.6f;
			Embers->SpawnRate = 6.f;
			Embers->Size = 6.f;
			Embers->EndSizeScale = 0.2f;
			Embers->SetupAttachment(RootComponent);
			Embers->SetRelativeLocation(Location + FVector(0, 0, Height + 60.f));
			Embers->RegisterComponent();
		}
	}
	else
	{
		PABVisuals::AddPart(this, RootComponent, EPABShape::Cylinder, Location + FVector(0, 0, Height * 0.5f), FRotator::ZeroRotator, FVector(0.12f, 0.12f, Height / 100.f), Metal);
		PABVisuals::AddPart(this, RootComponent, EPABShape::Cone, Location + FVector(0, 0, Height + 48.f), FRotator::ZeroRotator, FVector(0.5f, 0.5f, 0.3f), Metal);
		PABVisuals::AddPart(this, RootComponent, EPABShape::Sphere, Location + FVector(0, 0, Height + 18.f), FRotator::ZeroRotator, FVector(0.36f), PABVisuals::MakeGlow(this, Color, 10.f));
	}

	UPointLightComponent* Light = NewObject<UPointLightComponent>(this);
	Light->CreationMethod = EComponentCreationMethod::UserConstructionScript;
	Light->ComponentTags.Add(PABVisuals::GeneratedTag);
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(LampIntensity * (bBrazier ? 1.6f : 1.f));
	Light->SetLightColor(Color);
	Light->SetAttenuationRadius(bBrazier ? 1100.f : 800.f);
	Light->SetCastShadows(false);
	Light->SetupAttachment(RootComponent);
	Light->SetRelativeLocation(Location + FVector(0, 0, Height + 50.f));
	Light->RegisterComponent();
	AddInstanceComponent(Light);
	if (bBrazier)
	{
		FlickerLights.Add(Light);
		FlickerBase.Add(Light->Intensity);
	}
}

void APABArenaIsland::BuildCommonDecor()
{
	if (!GetWorld() || !GetWorld()->IsGameWorld())
	{
		return;
	}
	const bool bDay = Theme == EPABArenaTheme::Greenhouse;
	// Floating motes: pollen by day, fireflies by night.
	UPABParticles* Motes = NewObject<UPABParticles>(this);
	Motes->ComponentTags.Add(PABVisuals::GeneratedTag);
	Motes->Mode = EPABParticleMode::Wander;
	Motes->Color = bDay ? FLinearColor(1.f, 0.9f, 0.5f) : FLinearColor(0.7f, 1.f, 0.3f);
	Motes->GlowStrength = bDay ? 4.f : 14.f;
	Motes->MaxParticles = bDay ? 50 : 70;
	Motes->Size = bDay ? 7.f : 10.f;
	Motes->Velocity = FVector(40.f, 0.f, 0.f);
	Motes->Extent = FVector(RadiusX * 1.1f, RadiusY * 1.1f, 160.f);
	Motes->SetupAttachment(RootComponent);
	Motes->SetRelativeLocation(FVector(0, 0, 260.f));
	Motes->RegisterComponent();
}

void APABArenaIsland::BuildGreenhouseDecor()
{
	FRandomStream Rng(Seed + 11);
	const FLinearColor Petals[5] = {
		FLinearColor(1.f, 0.3f, 0.6f), FLinearColor(1.f, 0.85f, 0.1f), FLinearColor(0.95f, 0.95f, 1.f),
		FLinearColor(0.6f, 0.3f, 1.f), FLinearColor(1.f, 0.45f, 0.1f) };
	UMaterialInterface* Stem = PABVisuals::MakeToon(this, FLinearColor(0.1f, 0.5f, 0.08f));
	UMaterialInterface* Bush = PABVisuals::MakeToon(this, FLinearColor(0.08f, 0.45f, 0.12f));
	UMaterialInterface* Petal[5];
	for (int32 i = 0; i < 5; ++i)
	{
		Petal[i] = PABVisuals::MakeToon(this, Petals[i], 0.15f);
	}

	// Flower beds and round bushes along the rim.
	const int32 NumFlowers = 34;
	for (int32 i = 0; i < NumFlowers; ++i)
	{
		const float A = 2.f * PI * i / NumFlowers + Rng.FRandRange(-0.05f, 0.05f);
		const FVector Base = EllipsePoint(A, Rng.FRandRange(0.95f, 1.0f));
		if (i % 4 == 0)
		{
			PABVisuals::AddPart(this, RootComponent, EPABShape::Sphere, Base + FVector(0, 0, 30), FRotator::ZeroRotator, FVector(Rng.FRandRange(0.9f, 1.3f), Rng.FRandRange(0.9f, 1.3f), 0.8f), Bush);
			continue;
		}
		const float H = Rng.FRandRange(40.f, 90.f);
		PABVisuals::AddPart(this, RootComponent, EPABShape::Cylinder, Base + FVector(0, 0, H * 0.5f), FRotator::ZeroRotator, FVector(0.05f, 0.05f, H / 100.f), Stem);
		PABVisuals::AddPart(this, RootComponent, EPABShape::Sphere, Base + FVector(0, 0, H + 8.f), FRotator::ZeroRotator, FVector(0.45f, 0.45f, 0.22f), Petal[Rng.RandHelper(5)]);
		PABVisuals::AddPart(this, RootComponent, EPABShape::Sphere, Base + FVector(0, 0, H + 14.f), FRotator::ZeroRotator, FVector(0.16f), Petal[1]);
	}

	// Gazebo-greenhouse behind the far edge (camera looks toward -Y).
	const FVector Gazebo(0.f, -RadiusY - 550.f, -40.f);
	UMaterialInterface* White = PABVisuals::MakeToon(this, FLinearColor(0.95f, 0.95f, 0.92f));
	UMaterialInterface* Glass = PABVisuals::MakeGlow(this, FLinearColor(0.55f, 0.95f, 0.85f), 0.8f);
	PABVisuals::AddPart(this, RootComponent, EPABShape::Cylinder, Gazebo, FRotator::ZeroRotator, FVector(9.f, 9.f, 0.4f), PABVisuals::MakeToon(this, FLinearColor(0.7f, 0.6f, 0.5f)));
	for (int32 i = 0; i < 8; ++i)
	{
		const float A = 2.f * PI * i / 8;
		PABVisuals::AddPart(this, RootComponent, EPABShape::Cylinder, Gazebo + FVector(FMath::Cos(A) * 400.f, FMath::Sin(A) * 400.f, 220.f), FRotator::ZeroRotator, FVector(0.25f, 0.25f, 4.4f), White);
	}
	PABVisuals::AddPart(this, RootComponent, EPABShape::Sphere, Gazebo + FVector(0, 0, 440.f), FRotator::ZeroRotator, FVector(8.6f, 8.6f, 5.f), Glass);
	PABVisuals::AddPart(this, RootComponent, EPABShape::Sphere, Gazebo + FVector(0, 0, 700.f), FRotator::ZeroRotator, FVector(0.6f), PABVisuals::MakeGlow(this, FLinearColor(1.f, 0.8f, 0.3f), 8.f));
	PABVisuals::AddPart(this, RootComponent, EPABShape::Cone, Gazebo + FVector(0, 0, -400.f), FRotator(180, 0, 0), FVector(9.f, 9.f, 7.f), PABVisuals::MakeToon(this, FLinearColor(0.45f, 0.28f, 0.15f)));

	// Pumpkins & lamp posts on the rim.
	UMaterialInterface* Pumpkin = PABVisuals::MakeToon(this, FLinearColor(1.f, 0.4f, 0.02f));
	for (int32 i = 0; i < 6; ++i)
	{
		const float A = 2.f * PI * (i + 0.5f) / 6;
		PABVisuals::AddPart(this, RootComponent, EPABShape::Sphere, EllipsePoint(A, 0.93f, 25.f), FRotator::ZeroRotator, FVector(0.6f, 0.6f, 0.45f), Pumpkin);
		AddLamp(EllipsePoint(A + 0.25f, 0.95f), FLinearColor(1.f, 0.8f, 0.45f), 170.f, false);
	}

	// Floating islets with lollipop trees in the distance.
	UMaterialInterface* Rock = PABVisuals::MakeToon(this, FLinearColor(0.45f, 0.28f, 0.15f));
	UMaterialInterface* Grass = PABVisuals::MakeToon(this, FLinearColor(0.3f, 0.8f, 0.15f));
	UMaterialInterface* Trunk = PABVisuals::MakeToon(this, FLinearColor(0.4f, 0.2f, 0.07f));
	UMaterialInterface* Leaves = PABVisuals::MakeToon(this, FLinearColor(0.15f, 0.65f, 0.15f));
	for (int32 i = 0; i < 6; ++i)
	{
		const float A = 2.f * PI * i / 6 + 0.4f;
		const FVector C = EllipsePoint(A, Rng.FRandRange(1.7f, 2.3f), Rng.FRandRange(-500.f, 150.f));
		const float S = Rng.FRandRange(2.5f, 4.5f);
		PABVisuals::AddPart(this, RootComponent, EPABShape::Cylinder, C, FRotator::ZeroRotator, FVector(S, S, 0.4f), Grass);
		PABVisuals::AddPart(this, RootComponent, EPABShape::Cone, C + FVector(0, 0, -S * 60.f), FRotator(180, 0, 0), FVector(S, S, S * 1.1f), Rock);
		PABVisuals::AddPart(this, RootComponent, EPABShape::Cylinder, C + FVector(0, 0, 100.f), FRotator::ZeroRotator, FVector(0.3f, 0.3f, 2.f), Trunk);
		PABVisuals::AddPart(this, RootComponent, EPABShape::Sphere, C + FVector(0, 0, 250.f), FRotator::ZeroRotator, FVector(S * 0.6f), Leaves);
	}
}

void APABArenaIsland::BuildClocktowerDecor()
{
	FRandomStream Rng(Seed + 23);
	UMaterialInterface* Stone = PABVisuals::MakeToon(this, FLinearColor(0.3f, 0.25f, 0.4f));
	UMaterialInterface* Roof = PABVisuals::MakeToon(this, FLinearColor(0.15f, 0.12f, 0.45f));
	UMaterialInterface* Brick = PABVisuals::MakeToon(this, FLinearColor(0.6f, 0.2f, 0.15f));

	// Clocktower behind the far edge.
	const FVector Tower(0.f, -RadiusY - 750.f, 0.f);
	PABVisuals::AddPart(this, RootComponent, EPABShape::Cylinder, Tower + FVector(0, 0, 500.f), FRotator::ZeroRotator, FVector(5.f, 5.f, 16.f), Stone);
	PABVisuals::AddPart(this, RootComponent, EPABShape::Cone, Tower + FVector(0, 0, 1450.f), FRotator::ZeroRotator, FVector(6.5f, 6.5f, 6.f), Roof);
	PABVisuals::AddPart(this, RootComponent, EPABShape::Sphere, Tower + FVector(0, 0, 1780.f), FRotator::ZeroRotator, FVector(0.5f), PABVisuals::MakeGlow(this, FLinearColor(1.f, 0.85f, 0.3f), 10.f));
	PABVisuals::AddPart(this, RootComponent, EPABShape::Cylinder, Tower + FVector(0, 245.f, 950.f), FRotator(0, 0, 90.f), FVector(3.6f, 3.6f, 0.1f), PABVisuals::MakeGlow(this, FLinearColor(1.f, 0.9f, 0.6f), 3.f));
	UMaterialInterface* Hand = PABVisuals::MakeToon(this, FLinearColor(0.05f, 0.03f, 0.08f));
	PABVisuals::AddPart(this, RootComponent, EPABShape::Cube, Tower + FVector(0, 255.f, 1010.f), FRotator(0, 0, 0), FVector(0.1f, 0.05f, 1.3f), Hand);
	PABVisuals::AddPart(this, RootComponent, EPABShape::Cube, Tower + FVector(40.f, 255.f, 950.f), FRotator(0, 0, 0), FVector(0.9f, 0.05f, 0.1f), Hand);
	PABVisuals::AddPart(this, RootComponent, EPABShape::Cone, Tower + FVector(0, 0, -600.f), FRotator(180, 0, 0), FVector(7.f, 7.f, 9.f), Stone);

	// Chimneys with drifting embers along the rim.
	const bool bInGame = GetWorld() && GetWorld()->IsGameWorld();
	for (int32 i = 0; i < 5; ++i)
	{
		const float A = 2.f * PI * i / 5 + 0.3f;
		const FVector Base = EllipsePoint(A, 0.96f);
		PABVisuals::AddPart(this, RootComponent, EPABShape::Cylinder, Base + FVector(0, 0, 90.f), FRotator::ZeroRotator, FVector(0.55f, 0.55f, 1.8f), Brick);
		if (bInGame)
		{
			UPABParticles* Smoke = NewObject<UPABParticles>(this);
			Smoke->ComponentTags.Add(PABVisuals::GeneratedTag);
			Smoke->Color = FLinearColor(1.f, 0.5f, 0.15f);
			Smoke->GlowStrength = 8.f;
			Smoke->Velocity = FVector(30, 0, 140);
			Smoke->VelocitySpread = 25.f;
			Smoke->Extent = FVector(12.f);
			Smoke->Lifetime = 2.f;
			Smoke->SpawnRate = 5.f;
			Smoke->Size = 9.f;
			Smoke->EndSizeScale = 0.1f;
			Smoke->SetupAttachment(RootComponent);
			Smoke->SetRelativeLocation(Base + FVector(0, 0, 190.f));
			Smoke->RegisterComponent();
		}
	}

	// Lanterns and braziers.
	for (int32 i = 0; i < 8; ++i)
	{
		const float A = 2.f * PI * (i + 0.5f) / 8;
		AddLamp(EllipsePoint(A, 0.95f), FLinearColor(1.f, 0.6f, 0.25f), 150.f, false);
	}
	for (int32 i = 0; i < 4; ++i)
	{
		const float A = PI * 0.25f + PI * 0.5f * i;
		AddLamp(EllipsePoint(A, 0.8f), FLinearColor(1.f, 0.45f, 0.1f), 70.f, true);
	}

	// Moon & a starry sky shell.
	PABVisuals::AddPart(this, RootComponent, EPABShape::Sphere, FVector(-9000.f, -26000.f, 9000.f), FRotator::ZeroRotator, FVector(30.f), PABVisuals::MakeGlow(this, FLinearColor(0.85f, 0.9f, 1.f), 6.f));
	UInstancedStaticMeshComponent* Stars = NewObject<UInstancedStaticMeshComponent>(this);
	Stars->CreationMethod = EComponentCreationMethod::UserConstructionScript;
	Stars->ComponentTags.Add(PABVisuals::GeneratedTag);
	Stars->SetStaticMesh(PABVisuals::GetShape(EPABShape::Sphere));
	Stars->SetMaterial(0, PABVisuals::MakeGlow(this, FLinearColor(1.f, 0.95f, 0.85f), 12.f));
	Stars->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Stars->SetCastShadow(false);
	Stars->SetupAttachment(RootComponent);
	Stars->RegisterComponent();
	AddInstanceComponent(Stars);
	for (int32 i = 0; i < 260; ++i)
	{
		FVector Dir = Rng.GetUnitVector();
		Dir.Z = FMath::Abs(Dir.Z) * 0.8f + 0.05f;
		if (Dir.Y > 0.3f)
		{
			Dir.Y = -Dir.Y; // keep them mostly in the visible (far) half
		}
		Stars->AddInstance(FTransform(FRotator::ZeroRotator, Dir.GetSafeNormal() * 30000.f, FVector(Rng.FRandRange(0.6f, 1.8f))), false);
	}

	// Little rooftop islets around.
	for (int32 i = 0; i < 5; ++i)
	{
		const float A = 2.f * PI * i / 5 + 0.9f;
		const FVector C = EllipsePoint(A, Rng.FRandRange(1.7f, 2.2f), Rng.FRandRange(-600.f, 0.f));
		const float S = Rng.FRandRange(2.5f, 4.f);
		PABVisuals::AddPart(this, RootComponent, EPABShape::Cylinder, C, FRotator::ZeroRotator, FVector(S, S, 1.5f), Stone);
		PABVisuals::AddPart(this, RootComponent, EPABShape::Cone, C + FVector(0, 0, 75.f + S * 40.f), FRotator::ZeroRotator, FVector(S * 1.1f, S * 1.1f, S * 0.8f), Roof);
		PABVisuals::AddPart(this, RootComponent, EPABShape::Sphere, C + FVector(S * 50.f, 0, 40.f), FRotator::ZeroRotator, FVector(0.3f), PABVisuals::MakeGlow(this, FLinearColor(1.f, 0.75f, 0.3f), 10.f));
	}
}

void APABArenaIsland::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Time = GetWorld()->GetTimeSeconds();
	for (int32 i = 0; i < FlickerLights.Num(); ++i)
	{
		if (UPointLightComponent* L = FlickerLights[i])
		{
			const float F = 0.8f + 0.12f * FMath::Sin(Time * 11.f + i * 1.7f) + 0.08f * FMath::Sin(Time * 23.f + i);
			L->SetIntensity(FlickerBase[i] * F);
		}
	}
}

void APABArenaIsland::SetCrumble(float Alpha)
{
	if (!HasAuthority() || FMath::IsNearlyEqual(Alpha, CrumbleAlpha, 0.005f))
	{
		return;
	}
	CrumbleAlpha = Alpha;
	ApplyCrumble();
}

void APABArenaIsland::OnRep_Crumble()
{
	ApplyCrumble();
}

void APABArenaIsland::ApplyCrumble()
{
	const float Threshold = 1.f - CrumbleAlpha;
	TSet<int32> Dirty;
	int32 Puffs = 0;
	for (FTile& Tile : Tiles)
	{
		const bool bShould = CrumbleAlpha > 0.f && Tile.NormDist > Threshold;
		if (bShould == Tile.bCrumbled || !TileMeshes.IsValidIndex(Tile.Mesh))
		{
			continue;
		}
		Tile.bCrumbled = bShould;
		FTransform T = Tile.Transform;
		if (bShould)
		{
			T.SetLocation(T.GetLocation() - FVector(0, 0, 5000.f));
			T.SetScale3D(FVector(0.01f));
			if (Puffs++ < 6)
			{
				APABBurstActor::Spawn(GetWorld(), GetActorTransform().TransformPosition(Tile.Transform.GetLocation() + FVector(0, 0, 160.f)),
					{ FLinearColor(0.5f, 0.35f, 0.2f), FLinearColor(0.6f, 0.3f, 0.9f) }, 6, 250.f, 22.f, 0.8f, -600.f);
			}
		}
		TileMeshes[Tile.Mesh]->UpdateInstanceTransform(Tile.Instance, T, false, false, true);
		Dirty.Add(Tile.Mesh);
	}
	for (int32 M : Dirty)
	{
		TileMeshes[M]->MarkRenderStateDirty();
	}
}
