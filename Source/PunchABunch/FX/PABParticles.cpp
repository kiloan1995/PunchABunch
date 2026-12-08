// Copyright Punch A Bunch.
#include "FX/PABParticles.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "FX/PABVisuals.h"
#include "Materials/MaterialInstanceDynamic.h"

UPABParticles::UPABParticles()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	bTickInEditor = false;
	Rng.Initialize(FMath::Rand());
}

void UPABParticles::OnRegister()
{
	Super::OnRegister();
	if (GetWorld() && GetWorld()->IsGameWorld())
	{
		EnsureMesh();
	}
}

void UPABParticles::OnUnregister()
{
	if (Mesh)
	{
		Mesh->DestroyComponent();
		Mesh = nullptr;
	}
	Super::OnUnregister();
}

void UPABParticles::EnsureMesh()
{
	if (Mesh || !GetOwner())
	{
		return;
	}
	Mesh = NewObject<UInstancedStaticMeshComponent>(GetOwner(), NAME_None, RF_Transient);
	Mesh->SetStaticMesh(PABVisuals::GetShape(EPABShape::Sphere));
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCastShadow(false);
	Mesh->SetCanEverAffectNavigation(false);
	Material = PABVisuals::MakeGlow(this, Color, GlowStrength);
	Mesh->SetMaterial(0, Material);
	Mesh->SetupAttachment(this);
	if (bWorldSpace)
	{
		Mesh->SetUsingAbsoluteLocation(true);
		Mesh->SetUsingAbsoluteRotation(true);
		Mesh->SetUsingAbsoluteScale(true);
		Mesh->SetWorldTransform(FTransform::Identity);
	}
	Mesh->RegisterComponent();

	if (Mode == EPABParticleMode::Wander)
	{
		for (int32 i = 0; i < MaxParticles; ++i)
		{
			FParticle P;
			P.Pos = FVector(Rng.FRandRange(-Extent.X, Extent.X), Rng.FRandRange(-Extent.Y, Extent.Y), Rng.FRandRange(-Extent.Z, Extent.Z));
			P.Vel = Rng.GetUnitVector() * Velocity.Size();
			P.Phase = Rng.FRandRange(0.f, 2.f * PI);
			P.Life = 1.f;
			P.SizeMul = Rng.FRandRange(0.6f, 1.2f);
			Particles.Add(P);
		}
	}
}

void UPABParticles::SetColor(const FLinearColor& InColor, float InStrength)
{
	Color = InColor;
	if (InStrength >= 0.f)
	{
		GlowStrength = InStrength;
	}
	PABVisuals::SetColor(Material, Color, GlowStrength);
}

void UPABParticles::SpawnOne(const FVector& LocalVel)
{
	if (Particles.Num() >= MaxParticles)
	{
		return;
	}
	FParticle P;
	const FVector LocalPos(Rng.FRandRange(-Extent.X, Extent.X), Rng.FRandRange(-Extent.Y, Extent.Y), Rng.FRandRange(-Extent.Z, Extent.Z));
	const FVector JitteredVel = LocalVel + Rng.GetUnitVector() * VelocitySpread;
	if (bWorldSpace)
	{
		P.Pos = GetComponentTransform().TransformPosition(LocalPos);
		P.Vel = GetComponentTransform().TransformVectorNoScale(JitteredVel);
	}
	else
	{
		P.Pos = LocalPos;
		P.Vel = JitteredVel;
	}
	P.Life = Lifetime * Rng.FRandRange(0.7f, 1.3f);
	P.SizeMul = Rng.FRandRange(0.6f, 1.3f);
	P.Phase = Rng.FRandRange(0.f, 2.f * PI);
	Particles.Add(P);
}

void UPABParticles::Burst(int32 Count, float Speed)
{
	EnsureMesh();
	const int32 OldMax = MaxParticles;
	MaxParticles = FMath::Max(MaxParticles, Particles.Num() + Count);
	for (int32 i = 0; i < Count; ++i)
	{
		SpawnOne(Velocity + Rng.GetUnitVector() * Speed);
	}
	MaxParticles = FMath::Max(OldMax, Particles.Num());
}

void UPABParticles::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!Mesh)
	{
		return;
	}

	const float Time = GetWorld()->GetTimeSeconds();
	Transforms.Reset();

	if (Mode == EPABParticleMode::Wander)
	{
		const float Speed = Velocity.Size();
		for (FParticle& P : Particles)
		{
			// Smooth wandering: steer velocity with a slowly rotating random direction.
			const FVector Steer(FMath::Sin(Time * 0.7f + P.Phase), FMath::Cos(Time * 0.53f + P.Phase * 1.3f), FMath::Sin(Time * 0.9f + P.Phase * 0.7f) * 0.4f);
			P.Vel = (P.Vel + Steer * Speed * DeltaTime * 2.f).GetClampedToMaxSize(Speed);
			P.Pos += P.Vel * DeltaTime;
			// Wrap softly inside extent.
			for (int32 Axis = 0; Axis < 3; ++Axis)
			{
				if (FMath::Abs(P.Pos[Axis]) > Extent[Axis])
				{
					P.Vel[Axis] = -P.Vel[Axis];
					P.Pos[Axis] = FMath::Clamp(P.Pos[Axis], -Extent[Axis], Extent[Axis]);
				}
			}
			const float Pulse = 0.35f + 0.65f * FMath::Square(FMath::Sin(Time * 1.7f + P.Phase));
			const float S = Size * P.SizeMul * Pulse * Intensity / 100.f;
			Transforms.Add(FTransform(FQuat::Identity, P.Pos, FVector(S)));
		}
	}
	else
	{
		if (bEmitting && SpawnRate > 0.f && Intensity > 0.f)
		{
			SpawnAccumulator += DeltaTime * SpawnRate * Intensity;
			while (SpawnAccumulator >= 1.f)
			{
				SpawnAccumulator -= 1.f;
				SpawnOne(Velocity);
			}
		}
		for (int32 i = Particles.Num() - 1; i >= 0; --i)
		{
			FParticle& P = Particles[i];
			P.Age += DeltaTime;
			if (P.Age >= P.Life)
			{
				Particles.RemoveAtSwap(i);
				continue;
			}
			P.Vel += Acceleration * DeltaTime;
			P.Pos += P.Vel * DeltaTime;
			const float T = P.Age / P.Life;
			const float Grow = FMath::Min(1.f, T * 8.f);
			const float S = Size * P.SizeMul * Grow * FMath::Lerp(1.f, EndSizeScale, T) / 100.f;
			Transforms.Add(FTransform(FQuat::Identity, P.Pos, FVector(FMath::Max(S, 0.001f))));
		}
	}

	if (Mesh->GetInstanceCount() != Transforms.Num())
	{
		Mesh->ClearInstances();
		if (Transforms.Num() > 0)
		{
			Mesh->AddInstances(Transforms, false, bWorldSpace);
		}
	}
	else if (Transforms.Num() > 0)
	{
		Mesh->BatchUpdateInstancesTransforms(0, Transforms, bWorldSpace, true, true);
	}
}
