// Copyright Olinick Games. All Rights Reserved.


#include "ArenaComponents/CombatComponent.h"
#include "ArenaTypes/Team.h"
#include "Character/ArenaCharacter.h"
#include "Components/SphereComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/SkeletalMeshSocket.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Interfaces/CombatPlayerStateInterface.h"
#include "Interfaces/InteractWithCrosshairsInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundCue.h"
#include "TimerManager.h"
#include "Weapon/ProjectileGrenade.h"
#include "Weapon/ProjectileSmokeGrenade.h"
#include "Weapon/Shotgun.h"
#include "Weapon/MachineGun.h"
#include "Weapon/Weapon.h"

UCombatComponent::UCombatComponent()
{
	PrimaryComponentTick.bCanEverTick = true;

	SprintSpeed = 600.f;
	TiredSprintSpeed = 400.f;
	BaseWalkSpeed = 300.f;
	TiredBaseWalkSpeed = 200.f;
	AimWallkSpeed = 200.f;

	TraceQueryParams.AddIgnoredActor(GetOwner());
}

void UCombatComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UCombatComponent, EquippedWeapon);
	DOREPLIFETIME(UCombatComponent, SecondaryWeapon);
	DOREPLIFETIME(UCombatComponent, CarriedAmmo);
	DOREPLIFETIME(UCombatComponent, CombatState);
	DOREPLIFETIME(UCombatComponent, Grenades);
	DOREPLIFETIME(UCombatComponent, SmokeGrenades);
	DOREPLIFETIME(UCombatComponent, bHoldingTheFlag);
	DOREPLIFETIME(UCombatComponent, TheFlag);
	DOREPLIFETIME(UCombatComponent, bSprinting);
	DOREPLIFETIME(UCombatComponent, bWeaponsHasBeenSwapped);
	DOREPLIFETIME(UCombatComponent, ThrowingGrenadeType);
	DOREPLIFETIME(UCombatComponent, bAiming);
}

void UCombatComponent::PickupAmmo(EWeaponType WeaponType, int32 AmmoAmount)
{
	if (CarriedAmmoMap.Contains(WeaponType))
	{
		CarriedAmmoMap[WeaponType] = FMath::Clamp(CarriedAmmoMap[WeaponType] + AmmoAmount, 0, MaxCarriedAmmo);
		UpdateCarriedAmmo();
	} 
	if (EquippedWeapon && EquippedWeapon->IsEmpty() && EquippedWeapon->GetWeaponType() == WeaponType)
	{
		Reload();
	}
}

void UCombatComponent::BeginPlay()
{
	Super::BeginPlay();

	if (Character)
	{
		Character->GetCharacterMovement()->MaxWalkSpeed = BaseWalkSpeed;
	}
}

void UCombatComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearAllTimersForObject(this);
	}
	if (IsValid(EquippedWeapon))
	{
		EquippedWeapon->Destroy();
	}
	if (IsValid(SecondaryWeapon))
	{
		SecondaryWeapon->Destroy();
	}
}

void UCombatComponent::SetSprint(bool bPressingSprint) //Called localy or by server
{
	if (!Character) return;
	if (bPressingSprint)
	{
		if (Character->bIsCrouched) Character->UnCrouch();
	}
	if (CombatState != ECombatState::ECS_Unoccupied) return;
	
	if (Character->IsLocallyControlled())
	{
		if (bPressingSprint && Character->GetStamina() > Character->GetMinStamina())
		{
			bLocalySprinting = true;
		}
		else if (!bPressingSprint)
		{
			bLocalySprinting = false;
		}
	}

	if (Character->HasAuthority()) SetSprintOnServer(bPressingSprint);
	else ServerSetSprint(bPressingSprint);

	//if (bPressingSprint && Character->GetStamina() > Character->GetMinStamina())
	//{
	//	bSprinting = true; //
	//}
	//else if (!bPressingSprint)
	//{
	//	bSprinting = false;
	//	
	//}

	//ServerSetSprint(bPressingSprint);
}

void UCombatComponent::HandleSprint(bool bPressingSprint)
{
	if (!Character) return;

	if (bPressingSprint)
	{
		if (EquippedWeapon) EquippedWeapon->AttachWeaponToLeftHand(Character);
	}
	else
	{
		if (EquippedWeapon) EquippedWeapon->AttachWeaponToWeaponSocket(Character);
	}

	Character->bUseControllerRotationYaw = !bSprinting;
	Character->GetCharacterMovement()->bOrientRotationToMovement = bSprinting;
}

void UCombatComponent::ServerSetSprint_Implementation(bool bPressingSprint)
{
	SetSprintOnServer(bPressingSprint);
}

void UCombatComponent::SetSprintOnServer(bool bPressingSprint)
{
	if (!Character || CombatState != ECombatState::ECS_Unoccupied)
	{
		return;
	}

	if (bPressingSprint && Character->GetStamina() > Character->GetMinStamina())
	{
		bSprinting = true;
		Character->GetCharacterMovement()->MaxWalkSpeed = Character->IsInLowStamina() ? TiredSprintSpeed : SprintSpeed;
		HandleSprint(true);
		//if (EquippedWeapon) EquippedWeapon->AttachWeaponToLeftHand(Character);
	}
	else if (!bPressingSprint)
	{
		bSprinting = false;
		Character->bLocallySprinting = false;
		Character->GetCharacterMovement()->MaxWalkSpeed = Character->IsInLowStamina() ? TiredBaseWalkSpeed : BaseWalkSpeed;
		HandleSprint(false);
		//if (EquippedWeapon) EquippedWeapon->AttachWeaponToWeaponSocket(Character);
	}
}

void UCombatComponent::OnRep_Sprinting()
{
	if (bSprinting)
	{
		Character->GetCharacterMovement()->MaxWalkSpeed = Character->IsInLowStamina() ? TiredSprintSpeed : SprintSpeed;
	}
	else
	{
		Character->GetCharacterMovement()->MaxWalkSpeed = Character->IsInLowStamina() ? TiredBaseWalkSpeed : BaseWalkSpeed;
		Character->bLocallySprinting = false;
	}
	HandleSprint(bSprinting);
}

void UCombatComponent::LockMG()
{
	ServerLockMG();
}

void UCombatComponent::ServerLockMG_Implementation()
{
	AMachineGun* MG = Cast<AMachineGun>(EquippedWeapon);
	if (MG)
	{
		MG->TryLock();
	}
}

void UCombatComponent::FirePressed(bool bPressed) // Runs on the Local Machine
{
	bFirePressed = bPressed;

	if (bFirePressed)
	{
		Fire();
	}
}

void UCombatComponent::Fire()
{
	if (CanFire() && EquippedWeapon && Character)
	{
		bCanFire = false;
		if (EquippedWeapon)
		{
			CurrentCrosshairShootingFactor = CrosshairShootingFactor;
			switch (EquippedWeapon->FireType)
			{
			case EFireType::EFT_Projectile:
				FireProjectileWeapon();
				break;
			case EFireType::EFT_HitScan:
				FireHitScanWeapon();
				break;
			case EFireType::EFT_Shotgun:
				FireShotgunWeapon();
				break;
			}
			//* Recoil
			Character->AddControllerPitchInput(
				(bAiming || Character->bIsCrouched) ? -EquippedWeapon->GetRecoil() / 2.f : -EquippedWeapon->GetRecoil()
			);
		}	
		StartFireTimer();
	}
}

void UCombatComponent::FireProjectileWeapon()
{
	if (EquippedWeapon && Character)
	{
		HitTarget = EquippedWeapon->bUseScatter ? EquippedWeapon->TraceEndWithScatter(HitTarget) : HitTarget;
		if(!Character->HasAuthority()) LocalFire(HitTarget);
		ServerFire(HitTarget, EquippedWeapon->FireDelay);
	}
}

void UCombatComponent::FireHitScanWeapon()
{
	if (EquippedWeapon && Character)
	{
		//DrawDebugSphere(GetWorld(), HitTarget, 25.f, 12, FColor::Red, true);
		HitTarget = EquippedWeapon->bUseScatter ? EquippedWeapon->TraceEndWithScatter(HitTarget) : HitTarget;
		if (!Character->HasAuthority()) LocalFire(HitTarget);
		ServerFire(HitTarget, EquippedWeapon->FireDelay);
	}
}

void UCombatComponent::FireShotgunWeapon()
{
	AShotgun* Shotgun = Cast<AShotgun>(EquippedWeapon);
	if (Shotgun && Character)
	{
		TArray<FVector_NetQuantize> HitTargets;
		Shotgun->ShotgunTraceEndWithScatter(HitTarget, HitTargets);
		if (!Character->HasAuthority()) ShotgunLocalFire(HitTargets);
		ServerShotgunFire(HitTargets, EquippedWeapon->FireDelay);
	}
}

void UCombatComponent::LocalFire(const FVector_NetQuantize& TraceHitTarget)
{
	if (!EquippedWeapon) return;
	if (Character && CombatState == ECombatState::ECS_Unoccupied)
	{
		Character->PlayFireMontage(bAiming);
		EquippedWeapon->Fire(TraceHitTarget);
	}
}

void UCombatComponent::ShotgunLocalFire(const TArray<FVector_NetQuantize>& TraceHitTargets)
{
	AShotgun* Shotgun = Cast<AShotgun>(EquippedWeapon);
	if (!Shotgun || !Character) return;
	if (CombatState == ECombatState::ECS_Unoccupied)
	{
		Character->PlayFireMontage(bAiming);
		Shotgun->FireShotgun(TraceHitTargets);
	}
}

void UCombatComponent::ServerFire_Implementation(const FVector_NetQuantize& TraceHitTarget, float FireDelay) // Runs on the Server
{
	MulticastFire(TraceHitTarget);
}

bool UCombatComponent::ServerFire_Validate(const FVector_NetQuantize& TraceHitTarget, float FireDelay) // Runs on the Server
{
	if (EquippedWeapon)
	{
		return FMath::IsNearlyEqual(EquippedWeapon->FireDelay, FireDelay, .001f);
	}
	return true;
}

void UCombatComponent::MulticastFire_Implementation(const FVector_NetQuantize& TraceHitTarget) // Runs on the Server and on all Clients
{
	if (Character && Character->IsLocallyControlled() && !Character->HasAuthority()) return;
	LocalFire(TraceHitTarget);
}

void UCombatComponent::ServerShotgunFire_Implementation(const TArray<FVector_NetQuantize>& TraceHitTargets, float FireDelay)
{
	MulticastShotgunFire(TraceHitTargets);
}

bool UCombatComponent::ServerShotgunFire_Validate(const TArray<FVector_NetQuantize>& TraceHitTargets, float FireDelay) // Runs on the Server
{
	if (EquippedWeapon)
	{
		return FMath::IsNearlyEqual(EquippedWeapon->FireDelay, FireDelay, .001f);
	}
	return true;
}

void UCombatComponent::MulticastShotgunFire_Implementation(const TArray<FVector_NetQuantize>& TraceHitTargets)
{
	if (Character && Character->IsLocallyControlled() && !Character->HasAuthority()) return;
	ShotgunLocalFire(TraceHitTargets);
}

void UCombatComponent::EquipWeapon(AWeapon* WeaponToEquip)
{
	if (!Character || !WeaponToEquip || CombatState != ECombatState::ECS_Unoccupied) return;

	if (WeaponToEquip->GetWeaponType() == EWeaponType::EWT_Flag)
	{
		Character->Crouch();
		bHoldingTheFlag = true;
		WeaponToEquip->SetWeaponState(EWeaponState::EWS_Equipped);
		AttachFlagToLeftHand(WeaponToEquip);
		WeaponToEquip->SetOwner(Character);
		TheFlag = WeaponToEquip;
	}
	else
	{
		if (EquippedWeapon != nullptr && SecondaryWeapon == nullptr)
		{
			EquipSecondaryWeapon(WeaponToEquip);
		}
		else
		{
			EquipPrimaryWeapon(WeaponToEquip);
		}
		WeaponToEquip->EquipWeaponDelegate.Broadcast();
		Character->GetCharacterMovement()->bOrientRotationToMovement = false;
		Character->bUseControllerRotationYaw = true;
	}
	
}

void UCombatComponent::SwapWeapons() //Called only on Server
{
	if (CombatState != ECombatState::ECS_Unoccupied || !Character) return;

	CombatState = ECombatState::ECS_SwappingWeapons;
	Character->PlaySwapMontage();
	Character->bFinishSwapping = false;
	AWeapon* TempWeapon = EquippedWeapon;
	EquippedWeapon = SecondaryWeapon;
	SecondaryWeapon = TempWeapon;
	bWeaponsHasBeenSwapped = true;
	MulticastUpdateCharacterSpeeds();
}

void UCombatComponent::SwapAttachedWeapons() // Called by anim notify
{
	if (CombatState == ECombatState::ECS_Dead || !IsValid(EquippedWeapon) || !IsValid(SecondaryWeapon)) return;

	if (IsValid(Character) && Character->HasAuthority())
	{
		EquippedWeapon->SetWeaponState(EWeaponState::EWS_Equipped);
		SecondaryWeapon->SetWeaponState(EWeaponState::EWS_EquippedSecondary);
	}
	
	const FName ReloadSocket = EquippedWeapon->GetReloadSocket(); //Attach weapon to Right Hand or to Reload Socket on Right Hand
	if (ReloadSocket != FName())
	{
		EquippedWeapon->AttachWeaponToSocket(Character, ReloadSocket);
	}
	else
	{
		EquippedWeapon->AttachWeaponToRightHand(Character);
	}
	bLocallySwapPrimary = false;
	SecondaryWeapon->AttachWeaponToBack(Character);
	bLocallySwapSecondary = false;

	EquippedWeapon->UpdateHUDWeaponAmmo();
	UpdateCarriedAmmo();

	PlayEquipWeaponSound(EquippedWeapon);
}

void UCombatComponent::FinishSwap()
{
	if (!IsValid(Character) || CombatState == ECombatState::ECS_Dead) return;
	Character->bFinishSwapping = true;
	if(IsValid(EquippedWeapon)) EquippedWeapon->AttachWeaponToWeaponSocket(Character);
	if (Character->HasAuthority())
	{
		CombatState = ECombatState::ECS_Unoccupied;
		bWeaponsHasBeenSwapped = false;
		if (Character->IsLocallyControlled()) ReloadEmptyWeapon();
	}
}

void UCombatComponent::EquipPrimaryWeapon(AWeapon* WeaponToEquip)
{
	if (!WeaponToEquip) return;
	DropEquippedWeapon();
	EquippedWeapon = WeaponToEquip;
	EquippedWeapon->SetOwner(Character);
	EquippedWeapon->SetWeaponState(EWeaponState::EWS_Equipped);
	EquippedWeapon->AttachWeaponToWeaponSocket(Character);
	PlayEquipWeaponSound(EquippedWeapon);
	UpdateCarriedAmmo();
	ReloadEmptyWeapon();
	MulticastUpdateCharacterSpeeds();
}

void UCombatComponent::EquipSecondaryWeapon(AWeapon* WeaponToEquip)
{
	if (!WeaponToEquip) return;
	SecondaryWeapon = WeaponToEquip;
	SecondaryWeapon->SetOwner(Character);
	SecondaryWeapon->SetWeaponState(EWeaponState::EWS_EquippedSecondary);
	PlayEquipWeaponSound(WeaponToEquip);
	SecondaryWeapon->AttachWeaponToBack(Character);
}

void UCombatComponent::ReloadEmptyWeapon()
{
	if (Character && (!Character->IsLocallyControlled() || Character->bLocallySprinting)) return;
	if (IsValid(EquippedWeapon) && CombatState == ECombatState::ECS_Unoccupied && !bSprinting)
	{
		if (EquippedWeapon->IsEmpty())
		{
			Reload();
		}
		else if (EquippedWeapon->IsManualAction() && !EquippedWeapon->HasRoundChambered())
		{
			ChamberRound();
		}
	}
}

void UCombatComponent::PlayEquipWeaponSound(AWeapon* InWeapon)
{
	if (InWeapon && InWeapon->EquipSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, InWeapon->EquipSound, Character->GetActorLocation());
	}
}

void UCombatComponent::UpdateCarriedAmmo()
{
	if (EquippedWeapon && CarriedAmmoMap.Contains(EquippedWeapon->GetWeaponType()))
	{
		CarriedAmmo = CarriedAmmoMap[EquippedWeapon->GetWeaponType()];
	}
}

void UCombatComponent::DropEquippedWeapon()
{
	if (EquippedWeapon)
	{
		EquippedWeapon->Dropped();
		EquippedWeapon = nullptr;
	}
}

void UCombatComponent::DropSecondayWeapon()
{
	if (SecondaryWeapon)
	{
		SecondaryWeapon->Dropped();
		SecondaryWeapon = nullptr;
	}
}

void UCombatComponent::AttachFlagToLeftHand(AWeapon* Flag)
{
	if (!Flag || !Character || !Character->GetMesh()) return;

	const USkeletalMeshSocket* HandSocket = Character->GetMesh()->GetSocketByName(Flag->GetLeftHandSocketName());
	if (HandSocket)
	{
		HandSocket->AttachActor(Flag, Character->GetMesh());
	}
}

void UCombatComponent::OnRep_EquippedWeapon()
{
	if (CombatState == ECombatState::ECS_SwappingWeapons)
	{
		if (!Character->IsLocallyControlled()) return;
		else if (bLocallySwapPrimary) return;
	}

	if (EquippedWeapon && Character)
	{
		EquippedWeapon->SetWeaponState(EWeaponState::EWS_Equipped); // Make sure that SetWeaponState is called before attach weapon on clients
		EquippedWeapon->AttachWeaponToWeaponSocket(Character);
		PlayEquipWeaponSound(EquippedWeapon);

		Character->GetCharacterMovement()->bOrientRotationToMovement = false;
		Character->bUseControllerRotationYaw = true;
		EquippedWeapon->UpdateHUDWeaponAmmo();
		UpdateCarriedAmmo();
		ReloadEmptyWeapon();
	}
}

void UCombatComponent::OnRep_SecondaryWeapon()
{
	if (CombatState == ECombatState::ECS_SwappingWeapons)
	{
		if (!Character->IsLocallyControlled()) return;
		else if (bLocallySwapSecondary) return;
	}

	if (SecondaryWeapon && Character)
	{
		SecondaryWeapon->SetWeaponState(EWeaponState::EWS_EquippedSecondary);
		SecondaryWeapon->AttachWeaponToBack(Character);
	}
}

void UCombatComponent::OnRep_TheFlag()
{
	if (TheFlag)
	{
		TheFlag->SetWeaponState(EWeaponState::EWS_Equipped);
		AttachFlagToLeftHand(TheFlag);
	}
}

void UCombatComponent::UpdateAmmoValues()
{
	if (Character == nullptr || EquippedWeapon == nullptr) return;

	const int32 ReloadAmount = AmountToReload();
	if (CarriedAmmoMap.Contains(EquippedWeapon->GetWeaponType()))
	{
		CarriedAmmoMap[EquippedWeapon->GetWeaponType()] -= ReloadAmount;
		CarriedAmmo = CarriedAmmoMap[EquippedWeapon->GetWeaponType()];
	}
	EquippedWeapon->AddAmmo(ReloadAmount);
	EquippedWeapon->SetRoundChambered(true);
}


void UCombatComponent::Reload()
{
	if (CarriedAmmo > 0 && CombatState == ECombatState::ECS_Unoccupied && IsValid(EquippedWeapon) && !EquippedWeapon->IsFull() && !bLocallyReloading && !bSprinting)
	{
		ServerReload();
		HandleReload(); // Called Localy
		bLocallyReloading = true;
	}
}

void UCombatComponent::ServerReload_Implementation()
{
	if (Character == nullptr || EquippedWeapon == nullptr) return;

	CombatState = ECombatState::ECS_Reloading;
	if(!Character->IsLocallyControlled()) HandleReload();
}

void UCombatComponent::HandleReload()
{
	if (IsValid(Character))
	{
		if (EquippedWeapon)
		{
			if (EquippedWeapon->GetReloadSocket() != FName())
			{
				EquippedWeapon->AttachWeaponToSocket(Character, EquippedWeapon->GetReloadSocket());
			}
			else
			{
				EquippedWeapon->AttachWeaponToRightHand(Character);
			}
		}
		Character->PlayReloadMontage();
	}
}

int32 UCombatComponent::AmountToReload()
{
	if (EquippedWeapon)
	{
		const int32 RoomInMag = EquippedWeapon->GetMagCapacity() - EquippedWeapon->GetAmmo();
		if (CarriedAmmoMap.Contains(EquippedWeapon->GetWeaponType()))
		{
			const int32 AmountCarried = CarriedAmmoMap[EquippedWeapon->GetWeaponType()];
			const int32 Least = FMath::Min(RoomInMag, AmountCarried);
			return FMath::Clamp(RoomInMag, 0, Least);
		}
	}
	return 0;
}

void UCombatComponent::ServerChamberRound_Implementation()
{
	if (Character == nullptr || EquippedWeapon == nullptr || bSprinting) return;

	CombatState = ECombatState::ECS_RoundChambering;
	if (!Character->IsLocallyControlled()) HandleChamberRound();
}

void UCombatComponent::HandleChamberRound()
{
	if (IsValid(Character))
	{
		if (EquippedWeapon)
		{
			if (EquippedWeapon->GetReloadSocket() != FName())
			{
				EquippedWeapon->AttachWeaponToSocket(Character, EquippedWeapon->GetReloadSocket());
			}
			else
			{
				EquippedWeapon->AttachWeaponToRightHand(Character);
			}
		}
		Character->PlayChamberRoundMontage();
	}
}

void UCombatComponent::FinishReloading()
{
	bLocallyReloading = false;
	if (CombatState == ECombatState::ECS_Dead) return;
	if (IsValid(Character))
	{
		if (IsValid(EquippedWeapon))
		{
			EquippedWeapon->AttachWeaponToWeaponSocket(Character);
		}
		if (Character->HasAuthority())
		{
			CombatState = ECombatState::ECS_Unoccupied;
			UpdateAmmoValues();
		}
	}
	if (bFirePressed)
	{
		Fire();
	}
}

void UCombatComponent::ChamberRound()
{
	if (!bLocallyChamberRounding)
	{
		ServerChamberRound();
		HandleChamberRound(); // Called Localy
		bLocallyChamberRounding = true;
	}
}

void UCombatComponent::FinishChamberRounding()
{
	bLocallyChamberRounding = false;
	if (CombatState == ECombatState::ECS_Dead || !IsValid(EquippedWeapon)) return;
	if (IsValid(Character))
	{
		EquippedWeapon->AttachWeaponToWeaponSocket(Character);
		if (Character->HasAuthority())
		{
			CombatState = ECombatState::ECS_Unoccupied;
			EquippedWeapon->SetRoundChambered(true);
		}
	}
}

void UCombatComponent::OnRep_CombatState()
{
	switch (CombatState)
	{
	case ECombatState::ECS_Reloading:
		if(Character && !Character->IsLocallyControlled()) HandleReload();
		break;
	case ECombatState::ECS_RoundChambering:
		if (Character && !Character->IsLocallyControlled()) HandleChamberRound();
		break;
	case ECombatState::ECS_Unoccupied:
		if (bFirePressed)
		{
			Fire();
		}
		break;
	case ECombatState::ECS_TrowingGrenade:
		if (Character && !Character->IsLocallyControlled())
		{
			if (EquippedWeapon)
			{
				EquippedWeapon->AttachWeaponToLeftHand(Character);
			}
			PlayThrowGrenadeMontage();
			ShowAttachedGrenade(true);
		}
		break;
	case ECombatState::ECS_SwappingWeapons:
		if (Character && !Character->IsLocallyControlled())
		{
			Character->PlaySwapMontage();
		}
		break;
	}
}

void UCombatComponent::PlayThrowGrenadeMontage()
{
	const float GrenadeTime = Character->PlayThrowGrenadeMontage();
	Character->GetWorldTimerManager().SetTimer(GrenadeTimer, this, &UCombatComponent::GrenadeTimerFinished, GrenadeTime);
}

void UCombatComponent::ThrowGrenade(EGrenadeType GrenadeType)
{
	switch (GrenadeType)
	{
	case EGrenadeType::EGT_Frag:
		if (Grenades < 1) return;
		break;
	case EGrenadeType::EGT_Smoke:
		if (SmokeGrenades < 1) return;
		break;
	default:
		break;
	}
	if (CombatState != ECombatState::ECS_Unoccupied || !EquippedWeapon) return;
	CombatState = ECombatState::ECS_TrowingGrenade;

	if (Character)
	{
		PlayThrowGrenadeMontage();
		ThrowingGrenadeType = GrenadeType;
		if (EquippedWeapon)
		{
			if (Character->IsLocallyControlled() && EquippedWeapon->GetWeaponMesh1P()) EquippedWeapon->GetWeaponMesh1P()->SetVisibility(false);
			else EquippedWeapon->AttachWeaponToLeftHand(Character);
		}
		ShowAttachedGrenade(true);
		if (!Character->HasAuthority()) // Not in server
		{
			ServerThrowGrenade(GrenadeType);
		}
		else // In Server
		{
			switch (GrenadeType)
			{
			case EGrenadeType::EGT_Frag:
				Grenades = FMath::Clamp(Grenades - 1, 0, MaxGrenades);
				break;
			case EGrenadeType::EGT_Smoke:
				SmokeGrenades = FMath::Clamp(SmokeGrenades - 1, 0, MaxSmokeGrenades);
				break;
			default:
				break;
			}
		}
	}
}

void UCombatComponent::MulticastUpdateCharacterSpeeds_Implementation()
{
	if (EquippedWeapon && Character)
	{
		SprintSpeed = EquippedWeapon->GetSprintSpeed();
		TiredSprintSpeed = EquippedWeapon->GetTiredSprintSpeed();
		BaseWalkSpeed = EquippedWeapon->GetBaseWalkSpeed();
		TiredBaseWalkSpeed = EquippedWeapon->GetTiredBaseWalkSpeed();
		AimWallkSpeed = EquippedWeapon->GetAimWalkSpeed();
		Character->SetWeaponLookSpeed(EquippedWeapon->GetWeaponLookSpeed());
		Character->GetCharacterMovement()->MaxWalkSpeedCrouched = EquippedWeapon->GetCrouchedSpeed();
		if (bSprinting)
		{
			Character->GetCharacterMovement()->MaxWalkSpeed = Character->IsInLowStamina() ? TiredSprintSpeed : SprintSpeed;
		}
		else
		{
			Character->GetCharacterMovement()->MaxWalkSpeed = Character->IsInLowStamina() ? TiredBaseWalkSpeed : BaseWalkSpeed;
		}
	}
}

void UCombatComponent::ServerThrowGrenade_Implementation(EGrenadeType GrenadeType)
{
	switch (GrenadeType)
	{
	case EGrenadeType::EGT_Frag:
		if (Grenades < 1) return;
		break;
	case EGrenadeType::EGT_Smoke:
		if (SmokeGrenades < 1) return;
		break;
	default:
		break;
	}

	CombatState = ECombatState::ECS_TrowingGrenade;
	ThrowingGrenadeType = GrenadeType;

	if (Character)
	{
		PlayThrowGrenadeMontage();
		if (EquippedWeapon)
		{
			if (Character->IsLocallyControlled() && EquippedWeapon->GetWeaponMesh1P()) EquippedWeapon->GetWeaponMesh1P()->SetVisibility(false);
			else EquippedWeapon->AttachWeaponToLeftHand(Character);
		}

		ShowAttachedGrenade(true);
	}
	switch (GrenadeType)
	{
	case EGrenadeType::EGT_Frag:
		Grenades = FMath::Clamp(Grenades - 1, 0, MaxGrenades);
		break;
	case EGrenadeType::EGT_Smoke:
		SmokeGrenades = FMath::Clamp(SmokeGrenades - 1, 0, MaxSmokeGrenades);
		break;
	default:
		break;

	}
}

void UCombatComponent::OnRep_Grenades()
{
}

void UCombatComponent::OnRep_SmokeGrenades()
{
}

void UCombatComponent::ShowAttachedGrenade(bool bShow)
{
	if (IsValid(Character))
	{
		UStaticMeshComponent* GrenadeComponent;
		switch (ThrowingGrenadeType)
		{
		case EGrenadeType::EGT_Frag:
			GrenadeComponent = Character->GetAttachedGrenade();
			break;
		case EGrenadeType::EGT_Smoke:
			GrenadeComponent = Character->GetAttachedSmokeGrenade();
			break;
		default:
			GrenadeComponent = Character->GetAttachedGrenade();
		}
		if (GrenadeComponent) GrenadeComponent->SetVisibility(bShow);
	}
}

void UCombatComponent::ThrowGrenadeFinish()
{
	if (CombatState == ECombatState::ECS_Dead) return;
	CombatState = ECombatState::ECS_Unoccupied;
	if (EquippedWeapon)
	{
		if (Character->IsLocallyControlled() && EquippedWeapon->GetWeaponMesh1P()) EquippedWeapon->GetWeaponMesh1P()->SetVisibility(true);
		else EquippedWeapon->AttachWeaponToWeaponSocket(Character);
	}
	ShowAttachedGrenade(false);
}

void UCombatComponent::LaunchGrenade()
{
	if (CombatState == ECombatState::ECS_Dead) return;
	ShowAttachedGrenade(false);
	if (Character && Character->IsLocallyControlled())
	{
		switch (ThrowingGrenadeType)
		{
		case EGrenadeType::EGT_Frag:
			ServerLaunchGrenade(HitTarget);
			break;
		case EGrenadeType::EGT_Smoke:
			ServerLaunchSmokeGrenade(HitTarget);
			break;
		default:
			break;
		}
	}
}

void UCombatComponent::ServerLaunchGrenade_Implementation(const FVector_NetQuantize& TargetPoint)
{
	if (Character && GrenadeClass && Character->GetAttachedGrenade())
	{
		const FVector StartingLocation = Character->GetAttachedGrenade()->GetComponentLocation();
		FVector ToTarget = TargetPoint - StartingLocation;
		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = Character;
		SpawnParams.Instigator = Character;
		if (UWorld* World = GetWorld())
		{
			World->SpawnActor<AProjectileGrenade>(GrenadeClass, StartingLocation + 50.f * ToTarget.GetSafeNormal(), ToTarget.Rotation(), SpawnParams);
		}
	}
}

void UCombatComponent::ServerLaunchSmokeGrenade_Implementation(const FVector_NetQuantize& TargetPoint)
{
	if (Character && SmokeGrenadeClass && Character->GetAttachedSmokeGrenade())
	{
		const FVector StartingLocation = Character->GetAttachedSmokeGrenade()->GetComponentLocation();
		FVector ToTarget = TargetPoint - StartingLocation;
		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = Character;
		SpawnParams.Instigator = Character;
		if (UWorld* World = GetWorld())
		{
			World->SpawnActor<AProjectileSmokeGrenade>(SmokeGrenadeClass, StartingLocation + 50.f * ToTarget.GetSafeNormal(), ToTarget.Rotation(), SpawnParams);
		}
	}
}

void UCombatComponent::StartFireTimer()
{
	if (!EquippedWeapon || !Character) return;
	Character->GetWorldTimerManager().SetTimer(FireTimer, this, &UCombatComponent::FireTimerFinished, EquippedWeapon->FireDelay);
}

void UCombatComponent::FireTimerFinished()
{
	bCanFire = true;
	if (!EquippedWeapon) return;
	if (bFirePressed && EquippedWeapon->bAutomatic)
	{
		Fire();
	}
	ReloadEmptyWeapon();
}

bool UCombatComponent::CanFire()
{
	if (!EquippedWeapon || (Character && Character->GetCharacterMovement()->IsFalling()) || bSprinting) return false;
	if (bLocallyReloading || bLocallyChamberRounding) return false;
	if (!bCanFire || CombatState != ECombatState::ECS_Unoccupied) return false;
	if (EquippedWeapon->IsEmpty() || !EquippedWeapon->HasRoundChambered())
	{
		ReloadEmptyWeapon();
		return false;
	}
	return true;
}

bool UCombatComponent::CanAim()
{
	if (bLocallyReloading) return false;
	if (!bAiming &&
			(bSprinting ||
			CombatState != ECombatState::ECS_Unoccupied ||
			!EquippedWeapon ||
			(Character && Character->GetCharacterMovement()->IsFalling())))
		return false;
	return true;
}

void UCombatComponent::OnRep_CarriedAmmo()
{
	
}

void UCombatComponent::InitializeCarriedAmmo()
{
	CarriedAmmoMap.Emplace(EWeaponType::EWT_Pistol, StartingPistolAmmo);
	CarriedAmmoMap.Emplace(EWeaponType::EWT_AssaultRifle, StartingAssaultRifleAmmo);
	CarriedAmmoMap.Emplace(EWeaponType::EWT_CarbineRifle, StartingCarbineRifleAmmo);
	CarriedAmmoMap.Emplace(EWeaponType::EWT_RocketLauncher, StartingRocketAmmo);
	CarriedAmmoMap.Emplace(EWeaponType::EWT_SubmachineGun, StartingSMGAmmo);
	CarriedAmmoMap.Emplace(EWeaponType::EWT_Shotgun, StartingShotgunAmmo);
	CarriedAmmoMap.Emplace(EWeaponType::EWT_MachineGun, StartingMachineGunAmmo);
	CarriedAmmoMap.Emplace(EWeaponType::EWT_SniperRifle, StartingSniperAmmo);
	CarriedAmmoMap.Emplace(EWeaponType::EWT_GrenadeLauncher, StartingGrenadeLauncherAmmo);
}

bool UCombatComponent::CanSwapWeapons()
{
	return EquippedWeapon && SecondaryWeapon;
}

void UCombatComponent::OnRep_HoldingTheFlag()
{
	if (bHoldingTheFlag && Character && Character->IsLocallyControlled())
	{
		Character->Crouch();
	}
}

void UCombatComponent::GrenadeTimerFinished()
{
	if (CombatState == ECombatState::ECS_TrowingGrenade)
	{
		ThrowGrenadeFinish();
	}
}

void UCombatComponent::OnRep_Aiming()
{
}
