// Copyright Olinick Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WeaponTypes.h"
#include "ArenaTypes/Team.h"
#include "Weapon.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnEquipWeaponSignature);

UENUM(BlueprintType)
enum class EWeaponState : uint8
{
	EWS_Initial UMETA(DisplayName = "Initial State"),
	EWS_Equipped UMETA(DisplayName = "Equipped"),
	EWS_EquippedSecondary UMETA(DisplayName = "EquippedSecondary"),
	EWS_Dropped UMETA(DisplayName = "Dropped"),

	EWS_MAX UMETA(DisplayName = "DefaultMAX")
};

UENUM(BlueprintType)
enum class EFireType : uint8
{
	EFT_HitScan UMETA(DisplayName = "Hit Scan Weapon"),
	EFT_Projectile UMETA(DisplayName = "Projectile Weapon"),
	EFT_Shotgun UMETA(DisplayName = "Shotgun Weapon"),

	EFT_MAX UMETA(DisplayName = "DefaultMAX")
};

class AArenaCharacter;
class ABaseCharacter;
class AArenaPlayerController;

UCLASS()
class ARENAGRID_API AWeapon : public AActor
{
	GENERATED_BODY()
	
public:	
	AWeapon();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void OnRep_Owner() override;
	void UpdateHUDWeaponAmmo();
	void SetWeaponState(EWeaponState State);
	void SetSimulatePhysics(bool bEnabled);
	virtual void Fire(const FVector& HitTarget); //TODO: Acrescentar camera location para o Fire
	
	UFUNCTION(BlueprintCallable)
	void AmmoEject();

	virtual void PlayFireAnimation();
	virtual void Dropped();
	void AddAmmo(int32 AmmoToAdd);
	FVector TraceEndWithScatter(const FVector& HitTarget);
	virtual float GetRecoil();

	UFUNCTION(BlueprintNativeEvent)
	void SetOwnerVisibility(bool bVisible);
	/**
	* Textures for the weapon crosshairs
	*/

	//void DetachWeaponMeshFromPawn();

	void AttachWeaponToSocket(ABaseCharacter* Character, const FName& SocketName);
	virtual void AttachWeaponToWeaponSocket(ABaseCharacter* Character);
	void AttachWeaponToRightHand(ABaseCharacter* Character);
	void AttachWeaponToLeftHand(ABaseCharacter* Character);
	void AttachWeaponToBack(ABaseCharacter* Character);

	void SetWeaponMeshVisibility(bool bInVisibility);

	UFUNCTION(BlueprintCallable)
	void SetWeaponMesh1PVisibility(bool bInVisibility);

	virtual void SetAiming(bool bIsAiming);

	UPROPERTY(EditAnywhere, Category = "Weapon Properties")
	class UTexture2D* CrossHairsCenter;

	UPROPERTY(EditAnywhere, Category = "Weapon Properties")
	UTexture2D* CrossHairsLeft;

	UPROPERTY(EditAnywhere, Category = "Weapon Properties")
	UTexture2D* CrossHairsRight;

	UPROPERTY(EditAnywhere, Category = "Weapon Properties")
	UTexture2D* CrossHairsTop;

	UPROPERTY(EditAnywhere, Category = "Weapon Properties")
	UTexture2D* CrossHairsBottom;

	/**
	* Automatic Fire
	*/

	UPROPERTY(EditAnywhere, Category = "Weapon Properties")
	float FireDelay = .25f;

	UPROPERTY(EditAnywhere, Category = "Weapon Properties")
	bool bAutomatic = true;

	UPROPERTY(EditAnywhere, Category = "Weapon Properties")
	class USoundCue* EquipSound;

	/**
	* Enable or disable custom depth
	*/
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void EnableCustomDepth(bool bEnable);

	bool bCustomDepthEnabled;

	/**
	* Enable or disable custom depth END
	*/

	UPROPERTY(EditAnywhere)
	EFireType FireType;

	UPROPERTY(EditAnywhere, Category = "Weapon Scatter")
	bool bUseScatter = false;

	UPROPERTY(EditAnywhere, Category = "Weapon Scatter")
	bool bDrawDebugScatterSphere = false;

	FOnEquipWeaponSignature EquipWeaponDelegate;

	UPROPERTY(EditDefaultsOnly)
	bool bHideMesh1PIfAiming = false;

protected:
#if WITH_EDITOR
	void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void OnWeaponStateSet();
	virtual void OnEquipped();
	virtual void OnDropped();
	virtual void OnEquippedSecondary();
	bool UseServerSideRewind() const;

	UFUNCTION(BlueprintImplementableEvent)
	void OnWeaponMeshVisibilityChange(bool bIsVisible);

	UFUNCTION(BlueprintImplementableEvent)
	void OnWeaponMesh1PVisibilityChange(bool bIsVisible);

	UFUNCTION()
	virtual void OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	virtual void OnSphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon Properties")
	USkeletalMeshComponent* WeaponMesh;

	UPROPERTY(VisibleAnywhere, Category = "Weapon Properties")
	USkeletalMeshComponent* WeaponMesh1P;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon Properties")
	USkeletalMeshComponent* MagazineMesh;

	UPROPERTY(VisibleAnywhere, Category = "Weapon Properties")
	USkeletalMeshComponent* MagazineMesh1P;

	UPROPERTY(EditDefaultsOnly)
	FName MuzzleFlashSocketName = FName("MuzzleFlash");

	UPROPERTY(EditDefaultsOnly)
	FName RightHandSocketName = FName("RightHandWeaponSocket");

	UPROPERTY(EditDefaultsOnly)
	FName LeftHandSocketName = FName("LeftHandWeaponSocket");

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName WeaponSocketName = FName("WeaponSocket");

	UPROPERTY(EditDefaultsOnly)
	FName BackSocketName = FName("BackpackWeaponSocket");

	UPROPERTY(EditDefaultsOnly)
	FName AimingSocketName = FName("AimingSocket");

	/**
	* Trace end with scartter
	*/

	UPROPERTY(EditAnywhere, Category = "Weapon Scatter")
	float DistanceToSphere = 800.f;

	UPROPERTY(EditAnywhere, Category = "Weapon Scatter")
	float InnerSphereRadius = 0.f;

	UPROPERTY(EditAnywhere, Category = "Weapon Scatter")
	float SphereRadius = 75.f;

	UPROPERTY(EditAnywhere, Category = "Weapon Properties")
	float Damage = 20.f;

	UPROPERTY(EditAnywhere, Category = "Weapon Properties")
	float HeadShotDamage = 40.f;

	UPROPERTY(Replicated, EditAnywhere)
	bool bUseServerSideRewind = false;

	UFUNCTION()
	void OnPingTooHigh(bool bPingTooHigh);

	UPROPERTY(EditDefaultsOnly, Category = "Weapon Properties")
	EWeaponType WeaponType;

	UPROPERTY(EditAnywhere, Category = "Weapon Properties")
	float ImpulseMagnitude = 10000.f;

	UPROPERTY(EditAnywhere, Category = "Weapon Properties")
	class UAnimationAsset* FireAnimation;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon Properties")
	float FireOffset = 100.f;

	bool b1Person = false;

	UPROPERTY(Replicated)
	bool bFriendFire = false;

	UPROPERTY(EditDefaultsOnly)
	bool bIsManualAction = false;

	UPROPERTY(Replicated)
	bool bHasRoundChambered = true;

private:

	UPROPERTY(VisibleAnywhere, Category = "Weapon Properties")
	class USphereComponent* AreaSphere;

	UPROPERTY(ReplicatedUsing = OnRep_WeaponState, VisibleAnywhere, Category = "Weapon Properties")
	EWeaponState WeaponState;

	UFUNCTION()
	void OnRep_WeaponState();

	UPROPERTY(EditAnywhere, Category = "Weapon Properties")
	UParticleSystem* MuzzleFlash;

	UPROPERTY(EditAnywhere, Category = "Weapon Properties")
	USoundCue* FireSound;

	UPROPERTY(EditAnywhere, Category = "Weapon Properties")
	TSubclassOf<class ACasing> CasingClass;

	UPROPERTY(EditAnywhere, Category = "Weapon Properties")
	FName AmmoEjectSocketName = FName("AmmoEject");

	UPROPERTY(EditAnywhere, Category = "Weapon Properties", meta = (ClampMin = "0"))
	int32 Ammo;

	UFUNCTION(Client, Reliable)
	void ClientUpdateAmmo(int32 ServerAmmo);

	UFUNCTION(Client, Reliable)
	void ClientAddAmmo(int32 AmmoToAdd);

	UFUNCTION(Client, Reliable)
	void ClientPlayEquipSound();

	void SpendRound();

	UPROPERTY(EditAnywhere, Category = "Weapon Properties", meta = (ClampMin = "0"))
	int32 MagCapacity;

	// The number of unprocessed server requests for Ammo.
	// Increment in SpendRound, decremented in ClientUpdate
	int32 Sequence = 0;

	/**
	* Zoomed FOV while aiming
	*/

	UPROPERTY(EditAnywhere, Category = "Weapon Properties")
	float ZoomedFOV = 30.f;

	UPROPERTY(EditAnywhere, Category = "Weapon Properties")
	float ZoomInterpSpeed = 20.f;

	UPROPERTY(EditAnywhere, Category = "Weapon Properties")
	bool bWeaponHasPhysics = false;

	/**
	* Destroy Empty Weapon
	*/

	FTimerHandle DestroyWeaponTimer;
	UPROPERTY(EditAnywhere, Category = "Weapon Properties")
	float WeaponEmptyDestroyTime = 5.f;

	UPROPERTY(EditAnywhere, Category = "Weapon Properties")
	float WeaponDroppedDestroyTime = 60.f;

	UPROPERTY(EditAnywhere)
	ETeam Team;

	UPROPERTY(EditAnywhere, Category = "Weapon Properties")
	float Recoil = 1.f;

	UPROPERTY(EditAnywhere, Category = "Weapon Properties")
	FName ReloadSocket = FName("None");

	UPROPERTY()
	TWeakObjectPtr<AArenaPlayerController> OwnerPlayerController;

	UPROPERTY()
	TWeakObjectPtr<AArenaCharacter> CachedOwnerArenaCharacter;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon Properties")
	float SprintSpeed;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon Properties")
	float TiredSprintSpeed;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon Properties")
	float BaseWalkSpeed;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon Properties")
	float TiredBaseWalkSpeed;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon Properties")
	float AimWallkSpeed;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon Properties")
	float CrouchedSpeed;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon Properties")
	float WeaponLookSpeed;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon Properties")
	FName ChamberRoundSectionName;

public:	
	FORCEINLINE USphereComponent* GetAreaSphere() const { return AreaSphere; }
	FORCEINLINE EWeaponType GetWeaponType() const { return WeaponType; }
	FORCEINLINE USkeletalMeshComponent* GetWeaponMesh() const { return WeaponMesh; }
	
	UFUNCTION(BlueprintCallable)
	FORCEINLINE USkeletalMeshComponent* GetWeaponMesh1P() const { return WeaponMesh1P; }
	
	FORCEINLINE FName GetTipSocketName() const { return MuzzleFlashSocketName; }
	FORCEINLINE FName GetRightHandSocketName() const { return RightHandSocketName; }
	FORCEINLINE FName GetLeftHandSocketName() const { return LeftHandSocketName; }
	FORCEINLINE FName GetWeaponSocketName() const { return WeaponSocketName; }
	FORCEINLINE FName GetBackSocketName() const { return BackSocketName; }
	FORCEINLINE FName GetAimingSocketName() const { return AimingSocketName; }
	FORCEINLINE float GetZoomedFOV() const { return ZoomedFOV; }
	FORCEINLINE float GetZoomInterpSpeed() const { return ZoomInterpSpeed; }
	FORCEINLINE bool IsEmpty() { return Ammo <= 0; }
	FORCEINLINE bool IsFull() { return Ammo == MagCapacity; }
	FORCEINLINE int32 GetAmmo() { return Ammo; }
	FORCEINLINE int32 GetMagCapacity() { return MagCapacity; }
	FORCEINLINE float GetDamage() { return Damage; }
	FORCEINLINE float GetHeadShotDamage() { return HeadShotDamage; }
	ABaseCharacter* GetOwnerAsBaseCharacter();
	AArenaPlayerController* GetOwnerArenaController();
	FORCEINLINE ETeam GetTeam() const { return Team; }
	FORCEINLINE float GetImpulseMagnitude() const { return ImpulseMagnitude; }
	FORCEINLINE FName GetReloadSocket() const { return ReloadSocket; }
	void SetOwnerArenaCharacter(AArenaCharacter* InArenaCharacter);
	FORCEINLINE float GetSprintSpeed() { return SprintSpeed; }
	FORCEINLINE float GetTiredSprintSpeed() { return TiredSprintSpeed; }
	FORCEINLINE float GetBaseWalkSpeed() { return BaseWalkSpeed; }
	FORCEINLINE float GetTiredBaseWalkSpeed() { return TiredBaseWalkSpeed; }
	FORCEINLINE float GetAimWalkSpeed() { return AimWallkSpeed; }
	FORCEINLINE float GetCrouchedSpeed() { return CrouchedSpeed; }
	FORCEINLINE float GetWeaponLookSpeed() { return WeaponLookSpeed; }
	FORCEINLINE bool IsManualAction() { return bIsManualAction; }
	FORCEINLINE bool HasRoundChambered() { return bHasRoundChambered; }
	FORCEINLINE void SetRoundChambered(bool bInRoundChambered) { bHasRoundChambered = bInRoundChambered; }
	FORCEINLINE FName GetChamberRoundSectionName() { return ChamberRoundSectionName; }
};
