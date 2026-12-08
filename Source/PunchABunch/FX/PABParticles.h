// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "PABParticles.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;

UENUM(BlueprintType)
enum class EPABParticleMode : uint8
{
	/** Spawn continuously at SpawnRate (sparks, embers, flames, trails). */
	Stream,
	/** Fixed set of slow wandering, pulsing motes inside Extent (fireflies, pollen, dust). */
	Wander
};

/**
 * Tiny CPU particle system rendering glowing spheres through an instanced mesh.
 * Deliberately simple so the blockout has magical mood without authored Niagara assets;
 * swap for Niagara later via the same attach points.
 */
UCLASS(ClassGroup = (PunchABunch), meta = (BlueprintSpawnableComponent))
class PUNCHABUNCH_API UPABParticles : public USceneComponent
{
	GENERATED_BODY()

public:
	UPABParticles();

	UPROPERTY(EditAnywhere, Category = "Particles") EPABParticleMode Mode = EPABParticleMode::Stream;
	UPROPERTY(EditAnywhere, Category = "Particles") FLinearColor Color = FLinearColor(1.f, 0.7f, 0.2f);
	UPROPERTY(EditAnywhere, Category = "Particles") float GlowStrength = 8.f;
	UPROPERTY(EditAnywhere, Category = "Particles") int32 MaxParticles = 40;
	UPROPERTY(EditAnywhere, Category = "Particles") float SpawnRate = 20.f;
	UPROPERTY(EditAnywhere, Category = "Particles") float Lifetime = 1.f;
	/** Sphere diameter in cm at birth. */
	UPROPERTY(EditAnywhere, Category = "Particles") float Size = 10.f;
	/** Size multiplier at death (0 = shrink away). */
	UPROPERTY(EditAnywhere, Category = "Particles") float EndSizeScale = 0.f;
	/** Initial velocity in component space. */
	UPROPERTY(EditAnywhere, Category = "Particles") FVector Velocity = FVector(0, 0, 100);
	UPROPERTY(EditAnywhere, Category = "Particles") float VelocitySpread = 40.f;
	UPROPERTY(EditAnywhere, Category = "Particles") FVector Acceleration = FVector::ZeroVector;
	/** Spawn box half-extent (Stream) or wander volume (Wander). */
	UPROPERTY(EditAnywhere, Category = "Particles") FVector Extent = FVector(5.f);
	/** Simulate in world space so particles trail behind moving owners. */
	UPROPERTY(EditAnywhere, Category = "Particles") bool bWorldSpace = false;
	UPROPERTY(EditAnywhere, Category = "Particles") bool bEmitting = true;

	/** Emit Count particles at once (poofs, bursts). */
	void Burst(int32 Count, float Speed);
	void SetColor(const FLinearColor& InColor, float InStrength = -1.f);
	/** Scales spawn rate (0..1) e.g. to fade sparks while out of bounds. */
	void SetIntensity(float InIntensity) { Intensity = InIntensity; }

	virtual void OnRegister() override;
	virtual void OnUnregister() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	struct FParticle
	{
		FVector Pos;
		FVector Vel;
		float Age = 0.f;
		float Life = 1.f;
		float Phase = 0.f;
		float SizeMul = 1.f;
	};

	void SpawnOne(const FVector& Vel);
	void EnsureMesh();

	UPROPERTY(Transient) TObjectPtr<UInstancedStaticMeshComponent> Mesh;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> Material;

	TArray<FParticle> Particles;
	TArray<FTransform> Transforms;
	float SpawnAccumulator = 0.f;
	float Intensity = 1.f;
	FRandomStream Rng;
};
