// Copyright Olinick Games. All Rights Reserved.


#include "Weapon/HitScanWeapon.h"

#include "ArenaComponents/LagCompensationComponent.h"
#include "Character/ArenaCharacter.h"
#include "Engine/SkeletalMesh.h"
#include "Interfaces/CombatControllerInterface.h"
#include "Interfaces/CombatInterface.h"
#include "Interfaces/InteractWithCrosshairsInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Particles/ParticleSystemComponent.h"
#include "PlayerController/ArenaPlayerController.h"
#include "Sound/SoundCue.h"
#include "Weapon/Smoke.h"
#include "Weapon/WeaponTypes.h"

#include "DrawDebugHelpers.h"

AHitScanWeapon::AHitScanWeapon()
{
	FireType = EFireType::EFT_HitScan;
}

void AHitScanWeapon::Fire(const FVector& HitTarget)
{
	Super::Fire(HitTarget);
	//DrawDebugSphere(GetWorld(), HitTarget, SphereRadius, 12, FColor::Red, true);

	UWorld* World = GetWorld();
	if (!GetOwner() || !GetOwner()->Implements<UCombatInterface>()) return;
	ABaseCharacter* OwnerCharacter = ICombatInterface::Execute_GetThisAsBaseCharacter(GetOwner());
	if (!OwnerCharacter || !World) return;
	
	AController* InstigatorController = ICombatInterface::Execute_GetCombatController(GetOwner());

	if (GetWeaponMesh())
	{
		const FVector TraceStart = ICombatInterface::Execute_GetTraceStartLocation(OwnerCharacter);
		const FVector ToTarget = (HitTarget - TraceStart).GetSafeNormal();
		const FVector Start = TraceStart + (ToTarget * FireOffset);

		FHitResult FireHit;
		WeaponTraceHit(Start, HitTarget, FireHit);

		if (FireHit.GetActor() && InstigatorController)
		{
			if (!UseServerSideRewind() && HasAuthority())
			{
				UGameplayStatics::ApplyPointDamage(
					FireHit.GetActor(),
					FireHit.BoneName.ToString() == FString("head") ? HeadShotDamage : Damage,
					(GetActorLocation() - FireHit.ImpactPoint).GetSafeNormal() * ImpulseMagnitude,
					FireHit,
					InstigatorController,
					this,
					UDamageType::StaticClass()
				);
			}
			else if(UseServerSideRewind() && OwnerCharacter->IsLocallyControlled())
			{
				AController* OwnerController = OwnerCharacter->GetController();
				if (OwnerController && OwnerController->Implements<UCombatControllerInterface>() && 
					OwnerCharacter->GetLagCompensation() && FireHit.GetActor()->Implements<UCombatInterface>())
				{
					OwnerCharacter->GetLagCompensation()->ServerScoreRequest(
						ICombatInterface::Execute_GetThisAsBaseCharacter(FireHit.GetActor()),
						ICombatControllerInterface::Execute_GetServerTime(OwnerController) - ICombatControllerInterface::Execute_GetSingleTripTime(OwnerController),
						FireHit
					);
				}
			}
			
		}

		if (!bFriendFire && FireHit.GetActor() && FireHit.GetActor()->Implements<UInteractWithCrosshairsInterface>() &&
			IInteractWithCrosshairsInterface::Execute_IsFriend(OwnerCharacter, IInteractWithCrosshairsInterface::Execute_GetTeam(FireHit.GetActor())))
		{
			return;
		}

		if (FireHit.GetActor() && FireHit.GetActor()->ActorHasTag(FName("BaseCharacter")) && IsBloodEnabled() && BloodParticles)
		{
			UGameplayStatics::SpawnEmitterAtLocation(
				World,
				BloodParticles,
				FireHit.ImpactPoint,
				FireHit.ImpactNormal.Rotation()
			);
		}
		else if (ImpactParticles)
		{
			UGameplayStatics::SpawnEmitterAtLocation(
				World,
				ImpactParticles,
				FireHit.ImpactPoint,
				FireHit.ImpactNormal.Rotation()
			);
		}
		
		if (HitSound && FireHit.bBlockingHit)
		{
			UGameplayStatics::PlaySoundAtLocation(this, HitSound, FireHit.ImpactPoint);
		}
	}
}

void AHitScanWeapon::WeaponTraceHit(const FVector& TraceStart, const FVector& HitTarget, FHitResult& OutHit)
{
	if (UWorld* World = GetWorld())
	{
		FVector End = TraceStart + (HitTarget - TraceStart) * 1.25f;
		
		FCollisionQueryParams CollisionQueryParams = FCollisionQueryParams();
		CollisionQueryParams.AddIgnoredActor(GetOwner());

		TArray<AActor*> Smokes;
		UGameplayStatics::GetAllActorsOfClass(this, ASmoke::StaticClass(), Smokes);
		if (Smokes.Num() > 0) CollisionQueryParams.AddIgnoredActors(Smokes);

		World->LineTraceSingleByChannel(
			OutHit,
			TraceStart,
			End,
			ECollisionChannel::ECC_Visibility,
			CollisionQueryParams
		);
		FVector BeamEnd = End;
		if (OutHit.bBlockingHit)
		{
			BeamEnd = OutHit.ImpactPoint;

		}
		else
		{
			OutHit.ImpactPoint = End;
		}

		if (WeaponMesh1P && WeaponMesh && BeamParticles)
		{
			//const bool b1Person = GetOwnerAsArenaCharacter() && GetOwnerAsArenaCharacter()->IsLocallyControlled();
			const FVector MuzzleFlashLocation = b1Person ? WeaponMesh1P->GetSocketLocation(FName("MuzzleFlash")) : WeaponMesh->GetSocketLocation(FName("MuzzleFlash"));

			const FVector BeamStartLocation = MuzzleFlashLocation + (BeamEnd - MuzzleFlashLocation).GetSafeNormal() * FireOffset;

			UParticleSystemComponent* Beam = UGameplayStatics::SpawnEmitterAtLocation(
				World,
				BeamParticles,
				BeamStartLocation,
				FRotator::ZeroRotator,
				true
			);
			if (Beam)
			{
				Beam->SetVectorParameter(FName("Target"), BeamEnd);
			}
		}
		
	}
}

bool AHitScanWeapon::IsBloodEnabled()
{
	if (APlayerController* LocalController = UGameplayStatics::GetPlayerController(this, 0))
	{
		if (LocalController->Implements<UCombatControllerInterface>())
		{
			return ICombatControllerInterface::Execute_IsBloodEnabled(LocalController);
		}
	}
	return false;
}


