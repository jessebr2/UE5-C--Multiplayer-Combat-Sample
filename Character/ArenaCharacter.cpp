// Copyright Olinick Games. All Rights Reserved.


#include "Character/ArenaCharacter.h"
#include "ArenaComponents/BuffComponent.h"
#include "ArenaComponents/PlayerCombatComponent.h"
#include "ArenaGameplayTags.h"
#include "ArenaGrid/ArenaGrid.h"
#include "ArenaSettings/ArenaGameUserSettings.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "Library/FrontendFunctionLibrary.h"
#include "PlayerController/ArenaPlayerController.h"
#include "Subsystems/FrontendUISubsystem.h"
#include "Weapon/MachineGun.h"
#include "Weapon/Weapon.h"
#include "Widgets/HUD/Widget_CharacterOverlay.h"
#include "Widgets/Widget_PrimaryLayout.h"



AArenaCharacter::AArenaCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	FirstCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstCamera"));
	FirstCamera->SetupAttachment(GetCapsuleComponent());
	FirstCamera->SetRelativeLocation(FVector(-10.f, 0.f, 60.f));
	FirstCamera->bUsePawnControlRotation = true;

	Mesh1P = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("CharacterMesh1P"));
	Mesh1P->SetOnlyOwnerSee(true);
	Mesh1P->SetupAttachment(FirstCamera);
	Mesh1P->bCastDynamicShadow = false;
	Mesh1P->CastShadow = false;
	Mesh1P->SetRelativeLocation(FVector(-30.f, 0.f, -150.f));

	AttachedGrenade1P = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("AttachedGrenadeFirstPerson"));
	AttachedGrenade1P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	AttachedGrenade1P->SetupAttachment(Mesh1P, FName("GrenadeSocket"));
	AttachedGrenade1P->SetVisibility(false);
	AttachedGrenade1P->SetCastShadow(false);

	AttachedSmokeGrenade1P = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("AttachedSmokeGrenadeFirstPerson"));
	AttachedSmokeGrenade1P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	AttachedSmokeGrenade1P->SetupAttachment(Mesh1P, FName("GrenadeSocket"));
	AttachedSmokeGrenade1P->SetVisibility(false);
	AttachedSmokeGrenade1P->SetCastShadow(false);

	PlayerCombat = CreateDefaultSubobject<UPlayerCombatComponent>(TEXT("CombatComponent"));
	PlayerCombat->SetIsReplicated(true);
	Combat = PlayerCombat;
}

void AArenaCharacter::ClientShowSniperScopeWidget_Implementation(bool bShowScope)
{
	if (IsLocallyControlled() && Combat && Combat->EquippedWeapon)
	{
		//ShowSniperScopeWidget(bShowScope);
		Combat->EquippedWeapon->SetAiming(bShowScope);
	}
}

void AArenaCharacter::BeginPlay()
{
	Super::BeginPlay();
	Tags.Add(FName("ArenaCharacter"));

	if (bMenuMode)
	{
		SpawnDefaultWeapon();
		SetMeshVisibility(true);
		if (bCrouched) Crouch();
	}
}

void AArenaCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	RotateInPlace(DeltaTime);

	//ShowDebugCombatState(); // Debug
}

void AArenaCharacter::ShowDebugCombatState()
{
	if (Combat && GEngine)
	{
		FString CombatStateName;
		switch (Combat->CombatState)
		{
		case ECombatState::ECS_Unoccupied:
			CombatStateName = TEXT("Unoccupied");
			break;
		case ECombatState::ECS_Dead:
			CombatStateName = TEXT("Dead");
			break;
		case ECombatState::ECS_Reloading:
			CombatStateName = TEXT("Reloading");
			break;
		case ECombatState::ECS_SwappingWeapons:
			CombatStateName = TEXT("SwappingWeapons");
			break;
		case ECombatState::ECS_TrowingGrenade:
			CombatStateName = TEXT("TrowingGrenade");
			break;
		case ECombatState::ECS_LockingMG:
			CombatStateName = TEXT("LockingMG");
			break;
		case ECombatState::ECS_MAX:
			CombatStateName = TEXT("MAX");
			break;
		default:
			break;
		}
		GEngine->AddOnScreenDebugMessage(605, 2.f, FColor::Magenta, CombatStateName);
	}
}

void AArenaCharacter::StaminaSprintSpend(float DeltaTime)
{
	Stamina = FMath::Clamp(Stamina - SprintCost * DeltaTime, 0.f, MaxStamina);
	UpdateHUDStamina();

	if (!bInLowStamina && Stamina < LowStamina && Combat)
	{
		GetCharacterMovement()->MaxWalkSpeed = Combat->TiredSprintSpeed;
		bInLowStamina = true;
		LowStaminaDelegate.Broadcast(bInLowStamina);
	}

	if (Stamina == 0.f)
	{
		Combat->SetSprint(false);
	}
}

void AArenaCharacter::StaminaRecovery(float DeltaTime)
{
	if (bInLowStamina)
	{
		Stamina += .25f * StaminaRegen * DeltaTime;
		if (!(Stamina < LowStamina))
		{
			GetCharacterMovement()->MaxWalkSpeed = Combat->BaseWalkSpeed;
			bInLowStamina = false;
			LowStaminaDelegate.Broadcast(bInLowStamina);
		}
	}
	else
	{
		Stamina = FMath::Clamp(Stamina + StaminaRegen * DeltaTime, 0.f, MaxStamina);
	}
	UpdateHUDStamina();
}

void AArenaCharacter::PlayHitReactMontage()
{
	Super::PlayHitReactMontage();
	if (Health <= 0.f) return;
	if (Combat)
	{
		if (HasAuthority() || IsLocallyControlled())
		{
			bDisableGameplay = true;
		}
	}
}

void AArenaCharacter::HitReactFinish()
{
	if (HasAuthority())
	{
		Combat->CombatState = ECombatState::ECS_Unoccupied;
		bDisableGameplay = false;
	}
}

FVector AArenaCharacter::GetHeadLocation()
{
	if (IsLocallyControlled() && FirstCamera) return FirstCamera->GetComponentLocation();
	if (head) return head->GetComponentLocation();
	return GetActorLocation();
}

void AArenaCharacter::HandleReceiveDamage(float& Damage, AController* InstigatedBy, FVector& ShotFromDirection, FVector& HitLocation, const FName& BoneName)
{
	Super::HandleReceiveDamage(Damage, InstigatedBy, ShotFromDirection, HitLocation, BoneName);
	if (IsLocallyControlled() && Damage > 0.f)
	{
		if (Combat)
		{
			//if (Combat->bAiming) AimReleased();
			//if (Combat->bFirePressed) FireReleased();
			if (Combat->bLocallyReloading || Combat->CombatState == ECombatState::ECS_Reloading) Combat->FinishReloading();
		}
		
		SpawnBloodOnScreen(static_cast<int32>(DamageToHealth));
		UpdateHUDHealth();
		UpdateHUDShield();
	}
}

void AArenaCharacter::ScheduleRespawn()
{
	if (GetArenaPlayerController())
	{
		ArenaPlayerController->ScheduleRespawn(RespawnTime);
	}
}

void AArenaCharacter::AimOffset(float DeltaTime)
{
	if (Combat && Combat->EquippedWeapon == nullptr) return;

	float Speed = CalculateSpeed();
	bool bIsInAir = GetCharacterMovement()->IsFalling();

	if (Speed == 0.f && !bIsInAir) // standing still, not jumping
	{
		bRotateRootBone = true;
		FRotator CurrentAimRotation = FRotator(0.f, GetBaseAimRotation().Yaw, 0.f);
		FRotator DeltaAimRotation = UKismetMathLibrary::NormalizedDeltaRotator(CurrentAimRotation, StartingAimRotation);
		AO_Yaw = DeltaAimRotation.Yaw;
		if (TurningInPlace == ETurningInPlace::ETIP_NotTurning)
		{
			InterpAO_Yaw = AO_Yaw;
		}
		bUseControllerRotationYaw = true;
		TurnInPlace(DeltaTime);
	}
	if (Speed > 0.f || bIsInAir) // running or jumping
	{
		bRotateRootBone = false;

		StartingAimRotation = FRotator(0.f, GetBaseAimRotation().Yaw, 0.f);
		AO_Yaw = 0.f;
		bUseControllerRotationYaw = true;
		TurningInPlace = ETurningInPlace::ETIP_NotTurning;
	}
	CalculateAO_Pitch();
}

void AArenaCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	// Add Input Mapping Context
	if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		}
	}

	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ThisClass::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ThisClass::StopJumping);
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ThisClass::Move);
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &ThisClass::Look);
		EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Started, this, &ThisClass::InteractPressed);
		EnhancedInputComponent->BindAction(CrouchAction, ETriggerEvent::Started, this, &ThisClass::CrouchPressed);
		EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Started, this, &ThisClass::SprintPressed);
		EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Completed, this, &ThisClass::SprintReleased);
		EnhancedInputComponent->BindAction(AimAction, ETriggerEvent::Completed, this, &ThisClass::AimReleased);
		EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Started, this, &ThisClass::FirePressed);
		EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Completed, this, &ThisClass::FireReleased);
		EnhancedInputComponent->BindAction(ReloadAction, ETriggerEvent::Started, this, &ThisClass::ReloadPressed);
		EnhancedInputComponent->BindAction(GrenadeAction, ETriggerEvent::Started, this, &ThisClass::GrenadePressed);
		EnhancedInputComponent->BindAction(SmokeGrenadeAction, ETriggerEvent::Started, this, &ThisClass::SmokeGrenadePressed);
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void AArenaCharacter::Move(const FInputActionValue& Value)
{
	if (bDisableGameplay || bLockingMG) return;
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();

	if (Controller != nullptr)
	{
		// find out which way is forward
		const FRotator Rotation = Controller->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		// get forward vector
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

		// get right vector 
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		// add movement 
		AddMovementInput(ForwardDirection, MovementVector.Y);
		AddMovementInput(RightDirection, MovementVector.X);

		// Sprint

		if (bSprintPressed && Combat)
		{
			UPawnMovementComponent* MovementComponent = GetMovementComponent();
			if (MovementComponent && !MovementComponent->IsFalling() && !Combat->bLocallyChamberRounding && !Combat->bLocallyReloading)
			{
				bSprintPressed = false;
				bLocallySprinting = true;
				Combat->SetSprint(true);
			}
		}
	}
}

void AArenaCharacter::Look(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D LookAxisVector = Value.Get<FVector2D>();
	LookAxisVector *= LookSpeed;

	if (Controller != nullptr)
	{
		// add yaw and pitch input to controller
		if (bLockingMG && GetMachineGun())
		{
			const FRotator InitialControlRotation = MachineGun->GetInitialControlRotation();
			const FRotator CurrentRotation = Controller->GetControlRotation();
			const float NewPitch = FMath::ClampAngle(CurrentRotation.Pitch - LookAxisVector.Y, -9.f, 10.f);
			const float NewYaw = FMath::ClampAngle(CurrentRotation.Yaw + LookAxisVector.X, InitialControlRotation.Yaw - 25.f, InitialControlRotation.Yaw + 25.f);
			Controller->SetControlRotation(FRotator(NewPitch, NewYaw, 0.f));
			return;
		}

		LookAxisVector *= WeaponLookSpeed;

		if (Combat && Combat->bAiming)
		{
			if (Combat->EquippedWeapon && Combat->EquippedWeapon->GetWeaponType() == EWeaponType::EWT_SniperRifle)
			{
				LookAxisVector *= SniperLookSpeed;
			}
			else
			{
				LookAxisVector *= AimingLookSpeed;
			}
		}

		AddControllerPitchInput(LookAxisVector.Y);
		AddControllerYawInput(LookAxisVector.X);
	}
}

void AArenaCharacter::OnRep_Health(float LastHealth)
{
	Super::OnRep_Health(LastHealth);
	UpdateHUDHealth();

	if (Health < LastHealth)
	{
		if (IsLocallyControlled())
		{
			if (Combat)
			{
				if (Combat->bAiming) AimReleased();
				if (Combat->bFirePressed) FireReleased();
				if (Combat->bLocallyReloading || Combat->CombatState == ECombatState::ECS_Reloading) Combat->FinishReloading();
			}
			SpawnBloodOnScreen(static_cast<int32>(LastHealth - Health));
		}
	}
}

void AArenaCharacter::OnRep_Shield(float LastShield)
{
	Super::OnRep_Shield(LastShield);
	UpdateHUDShield();
}

void AArenaCharacter::OnRep_Stamina(float LastStamina)
{
	UpdateHUDStamina();

	if (!bInLowStamina && Stamina < LowStamina && Combat)
	{
		GetCharacterMovement()->MaxWalkSpeed = Combat->TiredSprintSpeed;
		bInLowStamina = true;
		LowStaminaDelegate.Broadcast(bInLowStamina);
	}

	if (bInLowStamina)
	{
		if (!(Stamina < LowStamina))
		{
			GetCharacterMovement()->MaxWalkSpeed = Combat->BaseWalkSpeed;
			bInLowStamina = false;
			LowStaminaDelegate.Broadcast(bInLowStamina);
		}
	}
}

void AArenaCharacter::OnRep_OverlappingWeapon(AWeapon* LastWeapon)
{
	if (GetArenaPlayerController()) ArenaPlayerController->ShowPickupWeaponWidget(IsValid(OverlappingWeapon) && !ICombatInterface::Execute_IsDead(this));
}

void AArenaCharacter::SpawnBloodOnScreen(int32 BloodSplashNumber)
{
	if (ActorHasTag(FName("Bot"))) return;
	if (IsBloodEnabled())
	{
		if (IsValid(BloodFullScreenClass))
		{
			UUserWidget* Blood = CreateWidget<UUserWidget>(GetWorld(), BloodFullScreenClass);
			Blood->AddToViewport();
		}
		for (int32 i = 0; i < BloodSplashNumber; i++)
		{
			SpawnBloodSplash();
		}
	}
	else
	{
		if (IsValid(NoBloodFullScreenClass))
		{
			UUserWidget* Blood = CreateWidget<UUserWidget>(GetWorld(), NoBloodFullScreenClass);
			Blood->AddToViewport();
		}
	}

	if (DamageCameraShakeClass)
	{
		UGameplayStatics::PlayWorldCameraShake(this, DamageCameraShakeClass, GetActorLocation(), 0.f, 100.f);
	}
}

void AArenaCharacter::SpawnBloodSplash()
{
	if (IsValid(BloodSplashClass))
	{
		UUserWidget* BloodSplash = CreateWidget<UUserWidget>(GetWorld(), BloodSplashClass);
		if (!BloodSplash) return;
		BloodSplash->AddToViewport();
		FVector2D Position = UWidgetLayoutLibrary::GetViewportSize(this);
		Position.X *= FMath::RandRange(0.f, 1.f);
		Position.Y *= FMath::RandRange(0.f, 1.f);
		BloodSplash->SetPositionInViewport(Position);
	}
}

FVector AArenaCharacter::GetCameraLocation()
{
	if (FirstCamera) return FirstCamera->GetComponentLocation();
	return FVector();
}

void AArenaCharacter::MulticastElim_Implementation(const EWeaponType& DroppedWeaponType, bool bPlayerLeftGame, FVector_NetQuantize Impulse, FVector_NetQuantize HitLocation, bool bHeadshot)
{
	Super::MulticastElim_Implementation(DroppedWeaponType, bPlayerLeftGame, Impulse, HitLocation, bHeadshot);
	if (GetArenaPlayerController())
	{
		//ArenaPlayerController->SetHUDWeaponAmmo(0);
		ArenaPlayerController->SetPlayerLeftGame(bPlayerLeftGame);
		ArenaPlayerController->ShowPickupWeaponWidget(false);
	}
	if (IsLocallyControlled()) PlayerCombat->CleanHUDCrosshairs();

	// Disable character movement
	bDisableGameplay = true;
	GetCharacterMovement()->DisableMovement();

	if (HelmetMesh) HelmetMesh->SetVisibility(!bHeadshot);
	if (BackpackMesh) BackpackMesh->SetVisibility(true);
	if (BackpouchMesh) BackpouchMesh->SetVisibility(true);

	if (IsLocallyControlled())
	{
		SpawnBloodOnScreen(LocalLastHealth);
		if (Combat && Combat->bAiming && Combat->EquippedWeapon /*DroppedWeaponType == EWeaponType::EWT_SniperRifle*/)
		{
			//ShowSniperScopeWidget(false);
			Combat->EquippedWeapon->SetAiming(false);
		}
	}
}

void AArenaCharacter::PossessedBy(AController* NewController)
{
	ArenaPlayerController = Cast<AArenaPlayerController>(NewController); //Assigned before Super to take advantage of Super's NetUpdate
	Super::PossessedBy(NewController);
	if (ArenaPlayerController)
	{
		ArenaPlayerController->ClearRespawnTimer();
	}
	const bool bLocallyControlled = IsLocallyControlled();
	SetMeshVisibility(!bLocallyControlled);

	//~ Push Character Overlay
	if (ArenaPlayerController && bLocallyControlled)
	{
		if (ArenaPlayerController->GetPrimaryLayout() && ArenaPlayerController->GetPrimaryLayout()->IsInViewport())
		{
			PushCharacterOverlay();
		}
		else
		{
			PushCharacterOverlayDelegateHandle = ArenaPlayerController->PrimaryLayoutReady.AddUObject(this, &ThisClass::PushCharacterOverlay);
		}
	}
	//~ End Push Character Overlay

	if (bLocallyControlled)
	{
		UpdateLogoTeam();

		if (UArenaGameUserSettings* Settings = UArenaGameUserSettings::Get())
		{
			SetLookSpeed(Settings->GetLookSpeed());
			SetAimingLookSpeed(Settings->GetAimingLookSpeed());
			SetSniperLookSpeed(Settings->GetSniperLookSpeed());
		}
	}
}

void AArenaCharacter::OnRep_Controller()
{
	Super::OnRep_Controller();
	ArenaPlayerController = GetController<AArenaPlayerController>();

	const bool b1PersonView = IsLocallyControlled();
	SetMeshVisibility(!b1PersonView);

	//~ Push Character Overlay
	if (ArenaPlayerController && IsLocallyControlled())
	{
		if (ArenaPlayerController->GetPrimaryLayout() && ArenaPlayerController->GetPrimaryLayout()->IsInViewport())
		{
			PushCharacterOverlay();
		}
		else
		{
			PushCharacterOverlayDelegateHandle = ArenaPlayerController->PrimaryLayoutReady.AddUObject(this, &ThisClass::PushCharacterOverlay);
		}
	}
	//~ End Push Character Overlay

	UpdateLogoTeam();
}

void AArenaCharacter::UnPossessed()
{
	ArenaPlayerController = nullptr; //Assigned before Super to take advantage of Super's NetUpdate
	Super::UnPossessed();
	if (IsLocallyControlled()) ChangeToThirdPersonView();
	else ClientUnPossessed();
}

void AArenaCharacter::PushCharacterOverlay()
{
	UFrontendUISubsystem::Get(this)->PushSoftWidgetToStackAsync(
		FrontendGameplayTags::Frontend_WidgetStack_GameHud_CharacterOverlay,
		UFrontendFunctionLibrary::GetFrontendSoftWidgetClassByTag(FrontendGameplayTags::Frontend_Widget_HUD_CharacterOverlay),
		[this](EAsyncPushWidgetState PushState, UWidget_ActivatableBase* PushedWidget)
		{
			if (PushState == EAsyncPushWidgetState::EAS_AfterActivated)
			{
				if (auto* CharacterOverlay = Cast<UWidget_CharacterOverlay>(PushedWidget))
				{
					CharacterOverlay->InitiateCharacterOverlay(this);
					UpdateHUDHealth();
					UpdateHUDShield();
					UpdateHUDStamina();
					UpdateHUDAmmo();
					UpdateHUDCarriedAmmo();
					UpdateHUDGrenades();
					UpdateHUDSmokeGrenades();
				}
			}
		}
	);
	if (ArenaPlayerController && ArenaPlayerController->PrimaryLayoutReady.IsBoundToObject(this))
	{
		ArenaPlayerController->PrimaryLayoutReady.Remove(PushCharacterOverlayDelegateHandle);
	}
}


void AArenaCharacter::SetOverlappingWeapon(AWeapon* Weapon)
{
	Super::SetOverlappingWeapon(Weapon);
	if (IsLocallyControlled() && GetArenaPlayerController())
	{
		ArenaPlayerController->ShowPickupWeaponWidget(IsValid(Weapon) && !ICombatInterface::Execute_IsDead(this));
	}
}

void AArenaCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	if (PlayerCombat)
	{
		PlayerCombat->ArenaCharacter = this;
	}
	if (Buff)
	{
		Buff->HealthChangedDelegate.AddDynamic(this, &ThisClass::UpdateHUDHealth);
		Buff->ShieldChangedDelegate.AddDynamic(this, &ThisClass::UpdateHUDShield);
	}
}

void AArenaCharacter::Die(AController* InstigatedBy, FVector& ShotFromDirection, FVector& HitLocation, const FName& BoneName)
{
	Super::Die(InstigatedBy, ShotFromDirection, HitLocation, BoneName);
	if (Controller && Controller->Implements<UCombatControllerInterface>())
	{
		ICombatControllerInterface::Execute_EnterGhostMode(Controller, this);
	}
}

void AArenaCharacter::ChangeToThirdPersonView()
{
	SetMeshVisibility(true);
	Mesh1P->SetVisibility(false);
}

void AArenaCharacter::ClientUnPossessed_Implementation()
{
	if (IsLocallyControlled()) ChangeToThirdPersonView();
}

void AArenaCharacter::SetMeshVisibility(bool bVisible)
{
	GetMesh()->SetOwnerNoSee(!bVisible);
	if (HelmetMesh) HelmetMesh->SetVisibility(bVisible);
	if (BackpackMesh) BackpackMesh->SetVisibility(bVisible);
	if (BackpouchMesh) BackpouchMesh->SetVisibility(bVisible);
}

UStaticMeshComponent* AArenaCharacter::GetAttachedGrenade() const
{
	if (IsLocallyControlled()) return AttachedGrenade1P;
	return AttachedGrenade;
}

UStaticMeshComponent* AArenaCharacter::GetAttachedSmokeGrenade() const
{
	if (IsLocallyControlled()) return AttachedSmokeGrenade1P;
	return AttachedSmokeGrenade;
}

void AArenaCharacter::PlayLockMGMontage(ELockDirection LockDirection)
{
	if (!Combat) return;
	FName SessionName;
	switch (LockDirection)
	{
	case ELockDirection::ELD_Lock:
		SessionName = FName("Lock");
		break;
	case ELockDirection::ELD_Unlock:
		SessionName = FName("Unlock");
		break;
	default:
		return;
	}
	if (HasAuthority()) Combat->CombatState = ECombatState::ECS_LockingMG;
	UAnimInstance* AnimInstance = GetAnimInstance();
	UAnimMontage* LockMGMontage = GetLockMGMontage();
	if (AnimInstance && LockMGMontage)
	{
		AnimInstance->Montage_Play(LockMGMontage);
		AnimInstance->Montage_JumpToSection(SessionName);
	}
}

UAnimInstance* AArenaCharacter::GetAnimInstance()
{
	return IsLocallyControlled() ? GetMesh1P()->GetAnimInstance() : GetMesh()->GetAnimInstance();
}

UAnimMontage* AArenaCharacter::GetReloadMontage()
{
	return IsLocallyControlled() ? ReloadMontage1P : ReloadMontage;
}

UAnimMontage* AArenaCharacter::GetChamberRoundMontage()
{
	return IsLocallyControlled() ? ChamberRoundMontage1P : ChamberRoundMontage;
}

UAnimMontage* AArenaCharacter::GetFireMontage()
{
	if (IsLocallyControlled())
	{
		return FireRifleMontage1P;
	}
	return Super::GetFireMontage();
}

UAnimMontage* AArenaCharacter::GetThrowGrenadeMontage()
{
	if (IsLocallyControlled())
	{
		return ThrowGrenadeMontage1P;
	}
	return Super::GetThrowGrenadeMontage();
}

UAnimMontage* AArenaCharacter::GetSwapWeaponMontage()
{
	if (IsLocallyControlled())
	{
		return SwapMontage1P;
	}
	return Super::GetSwapWeaponMontage();
}

UAnimMontage* AArenaCharacter::GetLockMGMontage()
{
	if (IsLocallyControlled())
	{
		return LockMG1PMontage;
	}
	return Super::GetLockMGMontage();
}

UAnimMontage* AArenaCharacter::GetHitReactMontage()
{
	if (IsLocallyControlled())
	{
		return !bSurrendered ? HitReactMontage1P : nullptr;
	}
	return Super::GetLockMGMontage();
}

AArenaPlayerController* AArenaCharacter::GetArenaPlayerController()
{
	if (!IsValid(ArenaPlayerController) && IsValid(Controller)) ArenaPlayerController = GetController<AArenaPlayerController>();
	return ArenaPlayerController;
}

bool AArenaCharacter::IsBloodEnabled()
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

void AArenaCharacter::UpdateHUDHealth()
{
	if (MaxHealth > 0.f)
	{
		const float HealthPercent = Health / MaxHealth;
		HealthChangedDelegate.Broadcast(HealthPercent);
	}
}

void AArenaCharacter::UpdateHUDShield()
{
	if (MaxShield > 0.f)
	{
		const float ShieldPercent = Shield / MaxShield;
		ShieldChangedDelegate.Broadcast(ShieldPercent);
	}
}

void AArenaCharacter::UpdateHUDStamina()
{
	if (MaxStamina > 0.f)
	{
		StaminaChangedDelegate.Broadcast(Stamina / MaxStamina);
	}
}

void AArenaCharacter::UpdateHUDAmmo()
{
	if (Combat && Combat->EquippedWeapon)
	{
		WeaponAmmoChangedDelegate.Broadcast(Combat->EquippedWeapon->GetAmmo());
	}
}

void AArenaCharacter::UpdateHUDCarriedAmmo()
{
	if (Combat)
	{
		CarriedAmmoChangedDelegate.Broadcast(Combat->CarriedAmmo);
	}
}

void AArenaCharacter::UpdateHUDGrenades()
{
	if (Combat)
	{
		GrenadesChangedDelegate.Broadcast(Combat->Grenades);
	}
}

void AArenaCharacter::UpdateHUDSmokeGrenades()
{
	if (Combat)
	{
		SmokeGrenadesChangedDelegate.Broadcast(Combat->SmokeGrenades);
	}
}

void AArenaCharacter::UpdateLogoTeam()
{
	if (GetArenaPlayerController())
	{
		ArenaPlayerController->UpdateLogoTeam();
	}
}

FVector AArenaCharacter::GetTraceStartLocation_Implementation()
{
	return GetCameraLocation();
}

void AArenaCharacter::InteractPressed()
{
	if (bDisableGameplay || bSurrendered) return;
	if (IsHoldingTheFlag()) return;

	if (PlayerCombat)
	{
		const bool bSwapWeapon = PlayerCombat->CanSwapWeapons() &&
			PlayerCombat->CombatState == ECombatState::ECS_Unoccupied &&
			OverlappingWeapon == nullptr;
		if (bSwapWeapon) if (PlayerCombat->bAiming) PlayerCombat->SetAiming(false); // If will swap weapons, set aiming false before

		if (PlayerCombat->CombatState == ECombatState::ECS_Unoccupied)
		{
			ServerInteractButtonPressed();
		}
		if (bSwapWeapon && !HasAuthority()) // Locally Swap
		{
			PlayerCombat->bLocallySwapPrimary = true;
			PlayerCombat->bLocallySwapSecondary = true;
			PlaySwapMontage();
			PlayerCombat->CombatState = ECombatState::ECS_SwappingWeapons;
			bFinishSwapping = false;
		}
	}
}

void AArenaCharacter::ServerInteractButtonPressed_Implementation()
{

	if (PlayerCombat && PlayerCombat->CombatState == ECombatState::ECS_Unoccupied)
	{
		if (OverlappingWeapon)
		{
			PlayerCombat->EquipWeapon(OverlappingWeapon);
			OverlappingWeapon = nullptr;
		}
		else if (PlayerCombat->CanSwapWeapons())
		{
			PlayerCombat->SwapWeapons();
		}
	}
}


void AArenaCharacter::CrouchPressed()
{
	if (bDisableGameplay || bLockingMG || (Combat && Combat->bSprinting) || bSurrendered) return;
	if (IsHoldingTheFlag()) return;

	if (bIsCrouched)
	{
		UnCrouch();
	}
	else
	{
		Crouch();
	}
}

void AArenaCharacter::AimReleased()
{
	if (PlayerCombat)
	{
		if (!PlayerCombat->bAiming && bDisableGameplay) return;

		if (PlayerCombat->EquippedWeapon && PlayerCombat->EquippedWeapon->GetWeaponType() == EWeaponType::EWT_MachineGun)
		{
			PlayerCombat->LockMG();
		}
		else
		{
			PlayerCombat->SetAiming(!PlayerCombat->bAiming);
		}
	}
}

void AArenaCharacter::GrenadePressed()
{
	if (bDisableGameplay || bLockingMG) return;

	if (IsHoldingTheFlag()) return;

	if (Combat)
	{
		Combat->ThrowGrenade(EGrenadeType::EGT_Frag);
	}
}

void AArenaCharacter::SmokeGrenadePressed()
{
	if (bDisableGameplay || bLockingMG) return;

	if (IsHoldingTheFlag()) return;

	if (Combat)
	{
		Combat->ThrowGrenade(EGrenadeType::EGT_Smoke);
	}
}
