// Copyright Olinick Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Character/BaseCharacter.h"
#include "ArenaCharacter.generated.h"

class AArenaPlayerState;
class UInputMappingContext;
class UInputAction;
class UCameraComponent;
class UPlayerCombatComponent;

struct FInputActionValue;

DECLARE_MULTICAST_DELEGATE_OneParam(FAttributeChangedDelegate, float /*InPercent*/)
DECLARE_MULTICAST_DELEGATE_OneParam(FIntAttributeChangedDelegate, int32 /*NewValue*/)

UCLASS()
class ARENAGRID_API AArenaCharacter : public ABaseCharacter
{
	GENERATED_BODY()

public:
	AArenaCharacter();
	virtual void Tick(float DeltaTime) override;
	void ShowDebugCombatState();
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual void MulticastElim_Implementation(const EWeaponType& DroppedWeaponType, bool bPlayerLeftGame, FVector_NetQuantize Impulse, FVector_NetQuantize HitLocation, bool bHeadshot = false);
	virtual void PossessedBy(AController* NewController) override;
	virtual void OnRep_Controller() override;
	virtual void UnPossessed() override;
	virtual void SetOverlappingWeapon(AWeapon* Weapon) override;
	virtual void PostInitializeComponents() override;
	virtual void Die(AController* InstigatedBy, FVector& ShotFromDirection, FVector& HitLocation, const FName& BoneName) override;

	UFUNCTION()
	void UpdateHUDHealth();
	UFUNCTION()
	void UpdateHUDShield();
	void UpdateHUDStamina();
	void UpdateHUDAmmo();
	void UpdateHUDCarriedAmmo();
	void UpdateHUDGrenades();
	void UpdateHUDSmokeGrenades();

	void UpdateLogoTeam();

	
	//~ Combat Interface
	virtual FVector GetTraceStartLocation_Implementation() override;
	//~ Combat Interface

	UFUNCTION(BlueprintImplementableEvent)
	void ShowSniperScopeWidget(bool bShowScope);

	UFUNCTION(Client, Reliable)
	void ClientShowSniperScopeWidget(bool bShowScope);

	//~ Delegates
	FAttributeChangedDelegate HealthChangedDelegate;
	FAttributeChangedDelegate ShieldChangedDelegate;
	FAttributeChangedDelegate StaminaChangedDelegate;
	FIntAttributeChangedDelegate WeaponAmmoChangedDelegate;
	FIntAttributeChangedDelegate CarriedAmmoChangedDelegate;
	FIntAttributeChangedDelegate GrenadesChangedDelegate;
	FIntAttributeChangedDelegate SmokeGrenadesChangedDelegate;
	FBoolAttributeChangedDelegate LowStaminaDelegate;
	//~ End Delegates

protected:
	virtual void BeginPlay() override;
	virtual FVector GetHeadLocation() override;
	virtual void HandleReceiveDamage(float& Damage, AController* InstigatedBy, FVector& ShotFromDirection, FVector& HitLocation, const FName& BoneName) override;
	virtual void ScheduleRespawn() override;
	virtual void AimOffset(float DeltaTime) override;

	virtual void OnRep_Health(float LastHealth) override;
	virtual void OnRep_Shield(float LastShield) override;
	virtual void OnRep_Stamina(float LastStamina) override;
	virtual void OnRep_OverlappingWeapon(AWeapon* LastWeapon) override;

	virtual void StaminaSprintSpend(float DeltaTime) override;
	virtual void StaminaRecovery(float DeltaTime) override;

	virtual void PlayHitReactMontage() override;
	virtual void HitReactFinish() override;

	void InteractPressed();
	void CrouchPressed();
	void AimReleased();
	void GrenadePressed();
	void SmokeGrenadePressed();

private:
	void PushCharacterOverlay();

	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);

	void SpawnBloodOnScreen(int32 BloodSplashNumber = 10);
	void SpawnBloodSplash();
	FVector GetCameraLocation();

	/**
	* Play Montages
	*/
	virtual void PlayLockMGMontage(ELockDirection LockDirection) override;

	virtual UAnimInstance* GetAnimInstance() override;
	virtual UAnimMontage* GetReloadMontage() override;
	virtual UAnimMontage* GetChamberRoundMontage() override;
	virtual UAnimMontage* GetFireMontage() override;
	virtual UAnimMontage* GetThrowGrenadeMontage() override;
	virtual UAnimMontage* GetSwapWeaponMontage() override;
	virtual UAnimMontage* GetLockMGMontage() override;
	virtual UAnimMontage* GetHitReactMontage() override;

	/**
	* Play Montages End
	*/

	void ChangeToThirdPersonView();
	void SetMeshVisibility(bool bVisible);

	UFUNCTION(Client, Reliable)
	void ClientUnPossessed();

	bool IsBloodEnabled();

	UFUNCTION(Server, Reliable)
	void ServerInteractButtonPressed();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (AllowPrivateAccess = "true"))
	UPlayerCombatComponent* PlayerCombat;

	UPROPERTY(VisibleAnywhere, Category = Camera)
	UCameraComponent* FirstCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Mesh, meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent* Mesh1P;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputMappingContext* DefaultMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction* JumpAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction* MoveAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction* LookAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction* InteractAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction* CrouchAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction* SprintAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction* AimAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction* FireAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction* ReloadAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction* GrenadeAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction* SmokeGrenadeAction;

	/**
	* Grenade
	*/
	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* AttachedGrenade1P;

	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* AttachedSmokeGrenade1P;
	/**
	* Grenade End
	*/
	UPROPERTY(EditDefaultsOnly)
	FName LeftHand1PSocketName = FName("LeftHand1PSocket");

	/**
	* Animation Montages
	*/
	UPROPERTY(EditAnywhere, Category = "Combat")
	UAnimMontage* FireRifleMontage1P;

	UPROPERTY(EditAnywhere, Category = "Combat")
	UAnimMontage* ReloadMontage1P;

	UPROPERTY(EditAnywhere, Category = "Combat")
	UAnimMontage* ChamberRoundMontage1P;

	UPROPERTY(EditAnywhere, Category = "Combat")
	UAnimMontage* HitReactMontage1P;

	UPROPERTY(EditAnywhere, Category = "Combat")
	UAnimMontage* ThrowGrenadeMontage1P;

	UPROPERTY(EditAnywhere, Category = "Combat")
	UAnimMontage* SwapMontage1P;

	UPROPERTY(EditAnywhere, Category = "Combat")
	UAnimMontage* LockMG1PMontage;
	/**
	* Animation Montages End
	*/

	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<UUserWidget> BloodFullScreenClass;

	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<UUserWidget> NoBloodFullScreenClass;

	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<UUserWidget> BloodSplashClass;

	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<class UCameraShakeBase> DamageCameraShakeClass;

	UPROPERTY()
	class AArenaPlayerController* ArenaPlayerController;

	FDelegateHandle PushCharacterOverlayDelegateHandle;

public:
	FORCEINLINE USkeletalMeshComponent* GetMesh1P() { return Mesh1P; }
	FORCEINLINE FName GetLeftHand1PSocketName() const { return LeftHand1PSocketName; }
	virtual UStaticMeshComponent* GetAttachedGrenade() const override;
	virtual UStaticMeshComponent* GetAttachedSmokeGrenade() const override;
	virtual USkeletalMeshComponent* GetCorrectMesh() override { return IsLocallyControlled() ? Mesh1P : GetMesh(); }
	AArenaPlayerController* GetArenaPlayerController();
	FORCEINLINE UCameraComponent* GetFirstCamera() const { return FirstCamera; }

};
