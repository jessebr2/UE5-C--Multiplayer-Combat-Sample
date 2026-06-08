// Copyright Olinick Games. All Rights Reserved.


#include "Weapon/ProjectileWeapon.h"
#include "Character/ArenaCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Interfaces/CombatInterface.h"
#include "Weapon/Projectile.h"

AProjectileWeapon::AProjectileWeapon()
{
	PrimaryActorTick.bCanEverTick = false;

	FireType = EFireType::EFT_Projectile;
}

void AProjectileWeapon::Fire(const FVector& HitTarget)
{
	Super::Fire(HitTarget);
	UWorld* World = GetWorld();
	if (World && GetWeaponMesh() && GetOwner() && GetOwner()->Implements<UCombatInterface>())
	{
		const FVector TraceStart = ICombatInterface::Execute_GetTraceStartLocation(GetOwner());

		//const FTransform TipSocketTransform = GetWeaponMesh()->GetSocketTransform(MuzzleFlashSocketName);
		const FVector ToTarget = (HitTarget - TraceStart).GetSafeNormal();
		const FVector SpawnPoint = TraceStart + (ToTarget * FireOffset);
		

		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = GetOwner();
		SpawnParams.Instigator = ICombatInterface::Execute_GetThisAsBaseCharacter(GetOwner());

		AProjectile* SpawnedProjectile = nullptr;
		if (bUseServerSideRewind && !GetOwner()->ActorHasTag(FName("Bot")))
		{
			if (SpawnParams.Instigator->HasAuthority()) // Server
			{
				if (SpawnParams.Instigator->IsLocallyControlled()) // Server, host - use replicated projectile
				{
					SpawnedProjectile = World->SpawnActor<AProjectile>(ProjectileClass, SpawnPoint, ToTarget.Rotation(), SpawnParams);
					SpawnedProjectile->bUseServerSideRewind = false;
					SpawnedProjectile->Damage = Damage;
					SpawnedProjectile->HeadShotDamage = HeadShotDamage;
					SpawnedProjectile->ImpulseMagnitude = ImpulseMagnitude;
					SpawnedProjectile->SetFriendFire(bFriendFire);
					SpawnedProjectile->SetActorToIgnore(SpawnParams.Owner);
				}
				else // Server, not locally controlled - spawn non-replicated projectile, SSR
				{
					SpawnedProjectile = World->SpawnActor<AProjectile>(ServerSideRewindProjectileClass, SpawnPoint, ToTarget.Rotation(), SpawnParams);
					SpawnedProjectile->bUseServerSideRewind = true;
					SpawnedProjectile->SetFriendFire(bFriendFire);
					SpawnedProjectile->SetActorToIgnore(SpawnParams.Owner);
				}
			}
			else // client, using SSR
			{
				if (SpawnParams.Instigator->IsLocallyControlled()) // Client, locally controlled, spawn nonreplicated projectile, use SSR
				{
					SpawnedProjectile = World->SpawnActor<AProjectile>(ServerSideRewindProjectileClass, SpawnPoint, ToTarget.Rotation(), SpawnParams);
					SpawnedProjectile->bUseServerSideRewind = true;
					SpawnedProjectile->TraceStart = SpawnPoint;
					SpawnedProjectile->InitialVelocity = SpawnedProjectile->GetActorForwardVector() * SpawnedProjectile->InitialSpeed;
					SpawnedProjectile->SetFriendFire(bFriendFire);
					SpawnedProjectile->SetActorToIgnore(SpawnParams.Owner);
				}
				else // Client, Not locally controlled - spawn non-replicated projectile, no SSR
				{
					SpawnedProjectile = World->SpawnActor<AProjectile>(ServerSideRewindProjectileClass, SpawnPoint, ToTarget.Rotation(), SpawnParams);
					SpawnedProjectile->bUseServerSideRewind = false;
					SpawnedProjectile->SetFriendFire(bFriendFire);
					SpawnedProjectile->SetActorToIgnore(SpawnParams.Owner);
				}
			}
		}
		else // Weapon not using SSR
		{
			if (SpawnParams.Instigator->HasAuthority())
			{
				SpawnedProjectile = World->SpawnActor<AProjectile>(ProjectileClass, SpawnPoint, ToTarget.Rotation(), SpawnParams);
				SpawnedProjectile->bUseServerSideRewind = false;
				SpawnedProjectile->Damage = Damage;
				SpawnedProjectile->HeadShotDamage = HeadShotDamage;
				SpawnedProjectile->SetActorToIgnore(SpawnParams.Owner);
			}
		}
	}
}
