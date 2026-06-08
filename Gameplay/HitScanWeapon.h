// Copyright Olinick Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Weapon/Weapon.h"
#include "HitScanWeapon.generated.h"

/**
 * 
 */
UCLASS()
class ARENAGRID_API AHitScanWeapon : public AWeapon
{
	GENERATED_BODY()
	
public:
	AHitScanWeapon();
	virtual void Fire(const FVector& HitTarget) override;

protected:
	void WeaponTraceHit(const FVector& TraceStart, const FVector& HitTarget, FHitResult& OutHit);

	UPROPERTY(EditAnywhere, Category = "Weapon Properties")
	class UParticleSystem* ImpactParticles;

	UPROPERTY(EditAnywhere, Category = "Weapon Properties")
	UParticleSystem* BloodParticles;

	UPROPERTY(EditAnywhere, Category = "Weapon Properties")
	USoundCue* HitSound;

private:
	bool IsBloodEnabled();

	UPROPERTY(EditAnywhere, Category = "Weapon Properties")
	UParticleSystem* BeamParticles;

};
