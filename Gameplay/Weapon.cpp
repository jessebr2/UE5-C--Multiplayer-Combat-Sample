// Copyright Olinick Games. All Rights Reserved.


#include "Weapon/Weapon.h"
#include "Animation/AnimationAsset.h"
#include "Character/ArenaCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/WidgetComponent.h"
#include "Character/BaseCharacter.h"
#include "GameMode/ArenaGameMode.h"
#include "Interfaces/CombatInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "Net/UnrealNetwork.h"
#include "PlayerController/ArenaPlayerController.h"
#include "Sound/SoundCue.h"
#include "Weapon/Casing.h"

AWeapon::AWeapon()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	SetReplicateMovement(true);

	WeaponMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("WeaponMesh"));
	WeaponMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	WeaponMesh->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Block);
	WeaponMesh->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Ignore);
	WeaponMesh->SetCollisionResponseToChannel(ECollisionChannel::ECC_Camera, ECollisionResponse::ECR_Ignore);
	WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetRootComponent(WeaponMesh);

	MagazineMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("MagazineMesh"));
	MagazineMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	MagazineMesh->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Block);
	MagazineMesh->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Ignore);
	MagazineMesh->SetCollisionResponseToChannel(ECollisionChannel::ECC_Camera, ECollisionResponse::ECR_Ignore);
	MagazineMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MagazineMesh->SetupAttachment(WeaponMesh, FName("MagazineSocket"));

	WeaponMesh1P = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("WeaponMesh1P"));
	WeaponMesh1P->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	WeaponMesh1P->bReceivesDecals = false;
	WeaponMesh1P->CastShadow = false;
	WeaponMesh1P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WeaponMesh1P->SetCollisionResponseToAllChannels(ECR_Ignore);
	WeaponMesh1P->SetupAttachment(GetRootComponent());
	WeaponMesh1P->SetVisibility(false);

	MagazineMesh1P = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("MagazineMesh1P"));
	MagazineMesh1P->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	MagazineMesh1P->bReceivesDecals = false;
	MagazineMesh1P->CastShadow = false;
	MagazineMesh1P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MagazineMesh1P->SetCollisionResponseToAllChannels(ECR_Ignore);
	MagazineMesh1P->SetupAttachment(WeaponMesh1P, FName("MagazineSocket"));
	MagazineMesh1P->SetVisibility(false);

	WeaponMesh->SetCustomDepthStencilValue(CUSTOM_DEPTH_BLUE);
	WeaponMesh->MarkRenderStateDirty();
	MagazineMesh->SetCustomDepthStencilValue(CUSTOM_DEPTH_BLUE);
	MagazineMesh->MarkRenderStateDirty();
	bCustomDepthEnabled = true;

	AreaSphere = CreateDefaultSubobject<USphereComponent>(TEXT("Area Sphere"));
	AreaSphere->SetupAttachment(RootComponent);
	AreaSphere->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
	AreaSphere->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Overlap);
	AreaSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	SprintSpeed = 600.f;
	TiredSprintSpeed = 400.f;
	BaseWalkSpeed = 300.f;
	TiredBaseWalkSpeed = 200.f;
	AimWallkSpeed = 200.f;
	CrouchedSpeed = 200.f;
	WeaponLookSpeed = 1.f;
}

#if WITH_EDITOR
void AWeapon::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	if (PropertyChangedEvent.Property)
	{
		FName PropertyName = PropertyChangedEvent.Property->GetFName();

		if (PropertyName == GET_MEMBER_NAME_CHECKED(AWeapon, MagCapacity) ||
			PropertyName == GET_MEMBER_NAME_CHECKED(AWeapon, Ammo))
		{
			Ammo = FMath::Clamp(Ammo, 0, MagCapacity);
		}
	}
}
#endif

void AWeapon::BeginPlay()
{
	Super::BeginPlay();
	EnableCustomDepth(bCustomDepthEnabled);

	if (WeaponState == EWeaponState::EWS_Initial || WeaponState == EWeaponState::EWS_Dropped)
	{
		AreaSphere->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	}
	AreaSphere->OnComponentBeginOverlap.AddDynamic(this, &AWeapon::OnSphereOverlap);
	AreaSphere->OnComponentEndOverlap.AddDynamic(this, &AWeapon::OnSphereEndOverlap);

	if (HasAuthority())
	{
		AArenaGameMode* ArenaGameMode = Cast<AArenaGameMode>(UGameplayStatics::GetGameMode(this));
		if (ArenaGameMode)
		{
			bFriendFire = ArenaGameMode->GetFriendFire();
		}
	}
	
}

void AWeapon::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(DestroyWeaponTimer);

	Super::EndPlay(EndPlayReason);
}

void AWeapon::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AWeapon, WeaponState);
	DOREPLIFETIME(AWeapon, bFriendFire);
	DOREPLIFETIME(AWeapon, bHasRoundChambered);
	DOREPLIFETIME_CONDITION(AWeapon, bUseServerSideRewind, COND_OwnerOnly);
}

void AWeapon::OnRep_Owner()
{
	Super::OnRep_Owner(); 
	if (Owner)
	{
		CachedOwnerArenaCharacter = Cast<AArenaCharacter>(Owner);
		UpdateHUDWeaponAmmo();
	}
	else
	{
		CachedOwnerArenaCharacter = nullptr;
	}
}

void AWeapon::OnEquipped()
{
	if (HasAuthority())
	{
		GetWorldTimerManager().ClearTimer(DestroyWeaponTimer);

		if (UseServerSideRewind())
		{
			if (GetOwnerArenaController() && !OwnerPlayerController.Get()->HighPingDelegate.IsBound())
			{
				OwnerPlayerController.Get()->HighPingDelegate.AddDynamic(this, &AWeapon::OnPingTooHigh);
			}
		}
	}
	AreaSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetSimulatePhysics(false);
	if (bWeaponHasPhysics)
	{
		WeaponMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		WeaponMesh->SetEnableGravity(true);
		WeaponMesh->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
	}

	EnableCustomDepth(false);
}

void AWeapon::OnEquippedSecondary()
{
	if (HasAuthority())
	{
		GetWorldTimerManager().ClearTimer(DestroyWeaponTimer);
		AreaSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	SetSimulatePhysics(false);
	if (bWeaponHasPhysics)
	{
		WeaponMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		WeaponMesh->SetEnableGravity(true);
		WeaponMesh->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
	}
	EnableCustomDepth(false);
}

bool AWeapon::UseServerSideRewind() const
{
	if(GetOwner() && GetOwner()->ActorHasTag(FName("Bot"))) return false;
	return bUseServerSideRewind;
}

void AWeapon::SetWeaponState(EWeaponState State)
{
	WeaponState = State;
	
	OnWeaponStateSet();
}

void AWeapon::OnWeaponStateSet()
{
	switch (WeaponState)
	{
	case EWeaponState::EWS_Equipped:
		OnEquipped();
		break;
	case EWeaponState::EWS_EquippedSecondary:
		OnEquippedSecondary();
		break;
	case EWeaponState::EWS_Dropped:
		OnDropped();
		break;
	}
}

void AWeapon::OnPingTooHigh(bool bPingTooHigh)
{
	bUseServerSideRewind = !bPingTooHigh;
}

void AWeapon::OnRep_WeaponState()
{
	switch (WeaponState)
	{
	case EWeaponState::EWS_Equipped:
		OnEquipped();
		break;
	case EWeaponState::EWS_Dropped:
		OnDropped();
		break;
	}
}

//void AWeapon::OnRep_Ammo()
//{
//	UpdateHUDWeaponAmmo();
//}

void AWeapon::UpdateHUDWeaponAmmo()
{
	if (CachedOwnerArenaCharacter.Get())
	{
		CachedOwnerArenaCharacter->WeaponAmmoChangedDelegate.Broadcast(GetAmmo());
	}
}

void AWeapon::ClientPlayEquipSound_Implementation()
{
	if (EquipSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, EquipSound, GetActorLocation());
	}
}

void AWeapon::SpendRound()
{
	if(Ammo > 0) Ammo = FMath::Clamp(Ammo - 1, 0, MagCapacity);
	UpdateHUDWeaponAmmo();
	if (HasAuthority())
	{
		ClientUpdateAmmo(Ammo);
	}
	else
	{
		Sequence++;
	}
}

void AWeapon::ClientUpdateAmmo_Implementation(int32 ServerAmmo)
{
	if (HasAuthority()) return;
	Ammo = ServerAmmo;
	Sequence--;
	Ammo -= Sequence;
	UpdateHUDWeaponAmmo();
}

void AWeapon::AddAmmo(int32 AmmoToAdd) //Called only on the server
{
	Ammo = FMath::Clamp(Ammo + AmmoToAdd, 0, MagCapacity);
	UpdateHUDWeaponAmmo();
	ClientAddAmmo(AmmoToAdd);
}

void AWeapon::ClientAddAmmo_Implementation(int32 AmmoToAdd) // Update Ammo on client, because Ammo is not replicated
{
	if (HasAuthority()) return;

	Ammo = FMath::Clamp(Ammo + AmmoToAdd, 0, MagCapacity);
	UpdateHUDWeaponAmmo();
}

void AWeapon::SetSimulatePhysics(bool bEnabled)
{
	WeaponMesh->SetMassOverrideInKg(NAME_None, 50.f);
	WeaponMesh->SetSimulatePhysics(bEnabled);
	WeaponMesh->SetEnableGravity(bEnabled);
	WeaponMesh->SetCollisionEnabled(bEnabled ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
}

void AWeapon::Fire(const FVector& HitTarget)
{
	UWorld* World = GetWorld();
	if (!World) return;

	PlayFireAnimation();
	const USkeletalMeshComponent* Mesh = b1Person ? WeaponMesh1P : WeaponMesh;

	if (MuzzleFlash && Mesh->DoesSocketExist(MuzzleFlashSocketName))
	{
		FTransform MuzzleFlashTransform = Mesh->GetSocketTransform(MuzzleFlashSocketName);
		UGameplayStatics::SpawnEmitterAtLocation(World, MuzzleFlash, MuzzleFlashTransform);
	}
	if (FireSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, FireSound, GetActorLocation());
	}
	if (!bIsManualAction)
	{
		AmmoEject();
	}
	SpendRound();
}

void AWeapon::AmmoEject()
{
	const USkeletalMeshComponent* Mesh = b1Person ? WeaponMesh1P : WeaponMesh;
	if (UWorld* World = GetWorld())
	{
		if (CasingClass && Mesh->DoesSocketExist(AmmoEjectSocketName))
		{
			FTransform SocketTransform = Mesh->GetSocketTransform(AmmoEjectSocketName);
			World->SpawnActor<ACasing>(CasingClass, SocketTransform.GetLocation(), SocketTransform.GetRotation().Rotator());
		}
	}	
}

void AWeapon::PlayFireAnimation()
{
	if (FireAnimation && WeaponMesh)
	{
		if(b1Person) WeaponMesh1P->PlayAnimation(FireAnimation, false);
		else WeaponMesh->PlayAnimation(FireAnimation, false);
	}
}

void AWeapon::Dropped() //Called on Server // Tratar o caso de dropar a arma e zerar o HUDWeaponAmmo
{
	SetWeaponState(EWeaponState::EWS_Dropped);
	FDetachmentTransformRules DetachRules(EDetachmentRule::KeepWorld, true);
	WeaponMesh->DetachFromComponent(DetachRules);
	if (GetOwnerArenaController() && OwnerPlayerController.Get()->HighPingDelegate.IsBound())
	{
		OwnerPlayerController.Get()->HighPingDelegate.RemoveDynamic(this, &AWeapon::OnPingTooHigh);
	}

	SetOwner(nullptr);
	CachedOwnerArenaCharacter = nullptr;
	TWeakObjectPtr<AWeapon> WeakThis(this);
	
	FTimerHandle EnableQueryHandle;
	GetWorldTimerManager().SetTimer(
		EnableQueryHandle, 
		[WeakThis]()
		{
			if (WeakThis.IsValid())
			{
				WeakThis->AreaSphere->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			}
		},
		1.f,
		false);

	if (IsEmpty())
	{
		if(WeakThis.IsValid()) GetWorldTimerManager().SetTimer(DestroyWeaponTimer, [WeakThis]() {WeakThis->Destroy(); }, WeaponEmptyDestroyTime, false);
	}
	else
	{
		if (WeakThis.IsValid()) GetWorldTimerManager().SetTimer(DestroyWeaponTimer, [WeakThis]() {WeakThis->Destroy(); }, WeaponDroppedDestroyTime, false);
	}
}

void AWeapon::OnDropped()
{
	WeaponMesh1P->AttachToComponent(GetRootComponent(), FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	SetWeaponMesh1PVisibility(false);
	
	SetWeaponMeshVisibility(true);
	
	WeaponMesh->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Block);
	WeaponMesh->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Ignore);
	WeaponMesh->SetCollisionResponseToChannel(ECollisionChannel::ECC_Camera, ECollisionResponse::ECR_Ignore);

	if (MagazineMesh)
	{
		MagazineMesh->SetVisibility(true);
		MagazineMesh->SetCustomDepthStencilValue(CUSTOM_DEPTH_BLUE);
		MagazineMesh->MarkRenderStateDirty();
	}

	SetSimulatePhysics(true);

	WeaponMesh->SetCustomDepthStencilValue(CUSTOM_DEPTH_BLUE);
	WeaponMesh->MarkRenderStateDirty();
	EnableCustomDepth(true);
}

void AWeapon::SetWeaponMeshVisibility(bool bInVisibility)
{
	WeaponMesh->SetVisibility(bInVisibility);
	OnWeaponMeshVisibilityChange(bInVisibility);
}

void AWeapon::SetWeaponMesh1PVisibility(bool bInVisibility)
{
	WeaponMesh1P->SetVisibility(bInVisibility);
	OnWeaponMesh1PVisibilityChange(bInVisibility);
}

void AWeapon::OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (WeaponState != EWeaponState::EWS_Initial && WeaponState != EWeaponState::EWS_Dropped) return;
	if (OtherActor)
	{
		if (ABaseCharacter* BaseCharacter = Cast<ABaseCharacter>(OtherActor))
		{
			if (WeaponType == EWeaponType::EWT_Flag && BaseCharacter->GetTeam() == Team) return;

			// Begin GET Only Ammo
			const AWeapon* EquippedWeapon = ICombatInterface::Execute_GetEquippedWeapon(BaseCharacter);
			const AWeapon* SecondaryWeapon = ICombatInterface::Execute_GetSecondaryWeapon(BaseCharacter);

			const EWeaponType& EquippedWeaponType = EquippedWeapon ? EquippedWeapon->GetWeaponType() : EWeaponType::EWT_None;
			const EWeaponType& SecondaryWeaponType = SecondaryWeapon ? SecondaryWeapon->GetWeaponType() : EWeaponType::EWT_None;

			if (EquippedWeaponType == WeaponType || SecondaryWeaponType == WeaponType)
			{
				ICombatInterface::Execute_PickupAmmo(BaseCharacter, WeaponType, MagCapacity * 2);
				if (EquipSound)
				{
					UGameplayStatics::PlaySoundAtLocation(this, EquipSound, GetActorLocation());
				}
				ClientPlayEquipSound();
				Destroy();
				return;
			}

			// End GET Only Ammo

			if (BaseCharacter->IsHoldingTheFlag()) return;
			BaseCharacter->SetOverlappingWeapon(this);
		}
	}
}

void AWeapon::OnSphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (OtherActor)
	{
		if (ABaseCharacter* BaseCharacter = Cast<ABaseCharacter>(OtherActor))
		{
			if (WeaponType == EWeaponType::EWT_Flag && BaseCharacter->GetTeam() == Team) return;
			if (BaseCharacter->IsHoldingTheFlag()) return;
			BaseCharacter->SetOverlappingWeapon(nullptr);
		}
	}
}

ABaseCharacter* AWeapon::GetOwnerAsBaseCharacter()
{
	if (GetOwner() && GetOwner()->Implements<UCombatInterface>())
	{
		return ICombatInterface::Execute_GetThisAsBaseCharacter(GetOwner());
	}
	return nullptr;
}

AArenaPlayerController* AWeapon::GetOwnerArenaController()
{
	if (ABaseCharacter* OwnerCharacter = GetOwnerAsBaseCharacter())
	{
		if (OwnerCharacter->ActorHasTag(FName("ArenaCharacter")))
		{
			if (!OwnerPlayerController.IsValid() || OwnerCharacter->GetController() != OwnerPlayerController.Get())
			{
				OwnerPlayerController = Cast<AArenaPlayerController>(OwnerCharacter->GetController());
			}
		}
	}
	return OwnerPlayerController.Get();
}

void AWeapon::SetOwnerArenaCharacter(AArenaCharacter* InArenaCharacter)
{
	CachedOwnerArenaCharacter = InArenaCharacter;
}

FVector AWeapon::TraceEndWithScatter(const FVector& HitTarget)
{
	if (AActor* OwnerActor = GetOwner())
	{
		if (OwnerActor->Implements<UCombatInterface>())
		{
			const FVector TraceStart = ICombatInterface::Execute_GetTraceStartLocation(OwnerActor);
			const FVector ToTargetNormalized = (HitTarget - TraceStart).GetSafeNormal();
			const FVector SphereCenter = TraceStart + ToTargetNormalized * DistanceToSphere;
			const FVector RandVec = UKismetMathLibrary::RandomUnitVector() * FMath::RandRange(InnerSphereRadius, SphereRadius);
			const FVector EndLoc = SphereCenter + RandVec;
			const FVector ToEndLoc = EndLoc - TraceStart;
			
			if (bDrawDebugScatterSphere)
			{
				DrawDebugSphere(GetWorld(), SphereCenter, SphereRadius, 12, FColor::Red, false, 10.f);
			}

			return FVector(TraceStart + ToEndLoc.GetSafeNormal() * TRACE_LENGTH);
		}
	}
	return FVector();	
}

float AWeapon::GetRecoil()
{
	return Recoil;
}

void AWeapon::AttachWeaponToSocket(ABaseCharacter* Character, const FName& SocketName)
{
	if (!Character || !WeaponMesh || !WeaponMesh1P) return;

	b1Person = Character->IsLocallyControlled() && !Character->IsMenuMode() && !Character->ActorHasTag(FName("Bot"));
	WeaponMesh->AttachToComponent(Character->GetMesh(), FAttachmentTransformRules::SnapToTargetIncludingScale, SocketName);
	SetWeaponMesh1PVisibility(b1Person);
	SetWeaponMeshVisibility(!b1Person);

	if (MagazineMesh && MagazineMesh1P)
	{
		MagazineMesh1P->SetVisibility(b1Person);
		MagazineMesh->SetVisibility(!b1Person);
	}

	if (b1Person)
	{
		// GetCorrectMesh to 1º Person always returns Mesh1P
		WeaponMesh1P->AttachToComponent(Character->GetCorrectMesh(), FAttachmentTransformRules::SnapToTargetIncludingScale, SocketName);
	}
}

void AWeapon::AttachWeaponToWeaponSocket(ABaseCharacter* Character)
{
	AttachWeaponToSocket(Character, GetWeaponSocketName());
}

void AWeapon::AttachWeaponToRightHand(ABaseCharacter* Character)
{
	AttachWeaponToSocket(Character, RightHandSocketName);
}

void AWeapon::AttachWeaponToLeftHand(ABaseCharacter* Character)
{
	AttachWeaponToSocket(Character, LeftHandSocketName);
}

void AWeapon::AttachWeaponToBack(ABaseCharacter* Character)
{
	if (!Character || !Character->GetMesh()|| !WeaponMesh) return;

	b1Person = Character->IsLocallyControlled() && !Character->IsMenuMode();

	WeaponMesh->AttachToComponent(Character->GetMesh(), FAttachmentTransformRules::SnapToTargetIncludingScale, BackSocketName);
	SetWeaponMeshVisibility(!b1Person);
	SetWeaponMesh1PVisibility(false);

	if (MagazineMesh && MagazineMesh1P)
	{
		MagazineMesh->SetVisibility(!b1Person);
		MagazineMesh1P->SetVisibility(false);
	}

	if (b1Person)
	{
		WeaponMesh1P->AttachToComponent(GetRootComponent(), FAttachmentTransformRules::SnapToTargetIncludingScale);
	}
}

void AWeapon::EnableCustomDepth_Implementation(bool bEnable)
{
	if (WeaponMesh)
	{
		WeaponMesh->SetRenderCustomDepth(bEnable);
	}
	if (MagazineMesh)
	{
		MagazineMesh->SetRenderCustomDepth(bEnable);
	}
	bCustomDepthEnabled = bEnable;
}

void AWeapon::SetOwnerVisibility_Implementation(bool bVisible)
{
	if (!GetWeaponMesh()) return;

	GetWeaponMesh()->bOwnerNoSee = !bVisible;
}

void AWeapon::SetAiming(bool bIsAiming)
{
}
