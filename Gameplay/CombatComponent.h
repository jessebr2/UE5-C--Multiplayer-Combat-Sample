// Copyright Olinick Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ArenaTypes/CombatState.h"
#include "ArenaTypes/GrenadeTypes.h"
#include "HUD/ArenaHUD.h"
#include "Weapon/WeaponTypes.h"

#include "CombatComponent.generated.h"

class AWeapon;

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent), BlueprintType)
class ARENAGRID_API UCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UCombatComponent();
	friend class ABaseCharacter;
	friend class AArenaCharacter;
	friend class ABotCharacter;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable)
	virtual void EquipWeapon(AWeapon* WeaponToEquip);

	void SwapWeapons();

	UFUNCTION(BlueprintCallable)
	void ThrowGrenadeFinish();

	UFUNCTION(BlueprintCallable)
	void FinishSwap();

	UFUNCTION(BlueprintCallable)
	void SwapAttachedWeapons();

	UFUNCTION(BlueprintCallable)
	void LaunchGrenade();

	UFUNCTION(Server, Reliable)
	void ServerLaunchGrenade(const FVector_NetQuantize& TargetPoint);

	UFUNCTION(Server, Reliable)
	void ServerLaunchSmokeGrenade(const FVector_NetQuantize& TargetPoint);

	void PickupAmmo(EWeaponType WeaponType, int32 AmmoAmount);

	UPROPERTY(VisibleAnywhere)
	bool bLocallyReloading = false;

	UPROPERTY(VisibleAnywhere)
	bool bLocallyChamberRounding = false;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual void SetSprint(bool bPressingSprint);
	void HandleSprint(bool bPressingSprint);

	UFUNCTION(Server, Reliable)
	void ServerSetSprint(bool bPressingSprint);

	void SetSprintOnServer(bool bPressingSprint);

	void LockMG();

	UFUNCTION(Server, Reliable)
	void ServerLockMG();

	UFUNCTION()
	void OnRep_EquippedWeapon();

	UFUNCTION()
	void OnRep_SecondaryWeapon();

	void FirePressed(bool bPressed); // Runs on the Local Machine

	void Fire();
	void FireProjectileWeapon();
	void FireHitScanWeapon();
	void FireShotgunWeapon();

	void LocalFire(const FVector_NetQuantize& TraceHitTarget);
	void ShotgunLocalFire(const TArray<FVector_NetQuantize>& TraceHitTargets);

	UFUNCTION(Server, Reliable, WithValidation) // Runs on the Server
	void ServerFire(const FVector_NetQuantize& TraceHitTarget, float FireDelay);

	UFUNCTION(NetMulticast, Reliable) // Runs on the Server and on all Clients
	void MulticastFire(const FVector_NetQuantize& TraceHitTarget);

	UFUNCTION(Server, Reliable, WithValidation) // Runs on the Server
	void ServerShotgunFire(const TArray<FVector_NetQuantize>& TraceHitTargets, float FireDelay);

	UFUNCTION(NetMulticast, Reliable) // Runs on the Server and on all Clients
	void MulticastShotgunFire(const TArray<FVector_NetQuantize>& TraceHitTargets);

	UFUNCTION(Server, Reliable)
	void ServerReload();

	void HandleReload();

	int32 AmountToReload();

	UFUNCTION(Server, Reliable)
	void ServerChamberRound();

	void HandleChamberRound();

	virtual void ThrowGrenade(EGrenadeType GrenadeType);

	UFUNCTION(Server, Reliable)
	void ServerThrowGrenade(EGrenadeType GrenadeType);

	UFUNCTION(NetMulticast, Reliable) // Runs on the Server and on all Clients
	void MulticastUpdateCharacterSpeeds(); //Must be called on Server

	UPROPERTY(Replicated)
	EGrenadeType ThrowingGrenadeType;

	UPROPERTY(EditAnywhere, Category = "Grenade")
	TSubclassOf<class AProjectileGrenade> GrenadeClass;

	UPROPERTY(EditAnywhere, Category = "Grenade")
	TSubclassOf<class AProjectileSmokeGrenade> SmokeGrenadeClass;

	virtual void DropEquippedWeapon();
	void DropSecondayWeapon();

	void AttachFlagToLeftHand(AWeapon* Flag);
	void ReloadEmptyWeapon();
	void PlayEquipWeaponSound(AWeapon* InWeapon);
	virtual void UpdateCarriedAmmo();
	virtual void Reload();
	virtual void FinishReloading();
	virtual void ChamberRound();
	virtual void FinishChamberRounding();
	void ShowAttachedGrenade(bool bShow);
	virtual void EquipPrimaryWeapon(AWeapon* WeaponToEquip);
	virtual void EquipSecondaryWeapon(AWeapon* WeaponToEquip);

	FVector HitTarget;

	UPROPERTY()
	class ABaseCharacter* Character;

	UPROPERTY(ReplicatedUsing = OnRep_EquippedWeapon, VisibleAnywhere)
	AWeapon* EquippedWeapon;

	UPROPERTY(ReplicatedUsing = OnRep_SecondaryWeapon, VisibleAnywhere)
	AWeapon* SecondaryWeapon;

	bool bLocallySwapPrimary = false;
	bool bLocallySwapSecondary = false;

	UPROPERTY(Replicated)
	bool bWeaponsHasBeenSwapped = false;

	UFUNCTION()
	void OnRep_TheFlag();

	UPROPERTY(ReplicatedUsing = OnRep_TheFlag)
	TObjectPtr<AWeapon> TheFlag;

	bool bWeaponAimTransition = false;

	bool bAimButtonPressed = false;

	UPROPERTY(ReplicatedUsing = OnRep_Sprinting)
	bool bSprinting;

	UPROPERTY(VisibleAnywhere)
	bool bLocalySprinting;

	UFUNCTION()
	void OnRep_Sprinting();

	UPROPERTY()
	float SprintSpeed;

	UPROPERTY()
	float TiredSprintSpeed;

	UPROPERTY()
	float BaseWalkSpeed;

	UPROPERTY()
	float TiredBaseWalkSpeed;

	UPROPERTY()
	float AimWallkSpeed;

	UPROPERTY(VisibleAnywhere)
	bool bFirePressed;

	bool bAimingEnemy;

	UFUNCTION()
	virtual void OnRep_Aiming();

	UPROPERTY(VisibleAnywhere, ReplicatedUsing = OnRep_Aiming)
	bool bAiming = false;

	bool bWasAiming = false;

	/**
	* HUD and crosshairs
	*/
	float CrosshairVelocityFactor;

	UPROPERTY(EditAnywhere, Category = "Combat")
	float CrosshairInAirFactor = 2.25f;
	float CurrentCrosshairInAirFactor;

	UPROPERTY(EditAnywhere, Category = "Combat")
	float CrosshairAimFactor = .4f;
	float CurrentCrosshairAimFactor;

	UPROPERTY(EditAnywhere, Category = "Combat")
	float CrosshairShootingFactor = 0.75f;
	float CurrentCrosshairShootingFactor;

	UPROPERTY(EditAnywhere, Category = "Combat")
	float CrosshairEnemyFactor = 0.35f;
	float CurrentCrosshairEnemyFactor;

	FHUDPackage HUDPackage;

	/**
	* Automatic fire
	*/

	void StartFireTimer();
	void FireTimerFinished();

	FTimerHandle FireTimer;

	bool CanFire();

	UPROPERTY(VisibleAnywhere)
	bool bCanFire = true;

	bool CanAim();

	UFUNCTION()
	virtual void OnRep_CarriedAmmo();

	// Carried ammo for the currently equipped weapon
	UPROPERTY(ReplicatedUsing = OnRep_CarriedAmmo)
	int32 CarriedAmmo;


	void InitializeCarriedAmmo();
	UPROPERTY(EditAnywhere)
	int32 StartingPistolAmmo = 30;

	UPROPERTY(EditAnywhere)
	int32 StartingCarbineRifleAmmo = 0;

	UPROPERTY(EditAnywhere)
	int32 StartingAssaultRifleAmmo = 0;

	UPROPERTY(EditAnywhere)
	int32 StartingRocketAmmo = 0;

	UPROPERTY(EditAnywhere)
	int32 StartingSMGAmmo = 0;

	UPROPERTY(EditAnywhere)
	int32 StartingShotgunAmmo = 0;

	UPROPERTY(EditAnywhere)
	int32 StartingMachineGunAmmo = 0;

	UPROPERTY(EditAnywhere)
	int32 StartingSniperAmmo = 0;

	UPROPERTY(EditAnywhere)
	int32 StartingGrenadeLauncherAmmo = 0;

	UPROPERTY(EditAnywhere)
	int32 MaxGrenades = 2;

	UFUNCTION()
	virtual void OnRep_Grenades();

	UPROPERTY(VisibleAnywhere, ReplicatedUsing = OnRep_Grenades)
	int32 Grenades = 2;

	UPROPERTY(EditAnywhere)
	int32 MaxSmokeGrenades = 2;

	UFUNCTION()
	virtual void OnRep_SmokeGrenades();

	UPROPERTY(VisibleAnywhere, ReplicatedUsing = OnRep_SmokeGrenades)
	int32 SmokeGrenades = 2;


	TMap<EWeaponType, int32> CarriedAmmoMap;

	UPROPERTY(EditAnywhere)
	int32 MaxCarriedAmmo = 500;

	UFUNCTION()
	void OnRep_CombatState();

	void PlayThrowGrenadeMontage();

	UPROPERTY(ReplicatedUsing = OnRep_CombatState, VisibleAnywhere)
	ECombatState CombatState = ECombatState::ECS_Unoccupied;

	virtual void UpdateAmmoValues();

	UPROPERTY(ReplicatedUsing = OnRep_HoldingTheFlag)
	bool bHoldingTheFlag = false;

	UFUNCTION()
	void OnRep_HoldingTheFlag();

	FTimerHandle GrenadeTimer;
	void GrenadeTimerFinished();

	FCollisionQueryParams TraceQueryParams;

public:	
	FORCEINLINE int32 GetGrenades() const { return Grenades; }
	bool CanSwapWeapons();

};
