#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "WhackTypes.generated.h"

// Matches Config/DefaultEngine.ini [/Script/Engine.CollisionProfile] DefaultChannelResponses:
// ECC_GameTraceChannel1 = 3DWidget (Trace)
// ECC_GameTraceChannel2 = Hammer   (Object)
// ECC_GameTraceChannel3 = Mole     (Object)
// ECC_GameTraceChannel4 = Decoy    (Object)
#define ECC_Hammer ECC_GameTraceChannel2
#define ECC_Mole   ECC_GameTraceChannel3
#define ECC_Decoy  ECC_GameTraceChannel4

class AActor;

UENUM(BlueprintType)
enum class EHitQuality : uint8
{
	Glancing UMETA(DisplayName = "Glancing"),
	Solid    UMETA(DisplayName = "Solid"),
	Critical UMETA(DisplayName = "Critical")
};

UENUM(BlueprintType)
enum class EWhackTargetType : uint8
{
	Mole  UMETA(DisplayName = "Mole"),
	Decoy UMETA(DisplayName = "Decoy")
};

USTRUCT(BlueprintType)
struct FHitData
{
	GENERATED_BODY()

	/** Normalized 0.0 to 1.0+ strength based on velocity and impact angle */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Physics")
	float HitStrength = 1.0f;

	/** Raw hammer head speed (cm/s) at impact */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Physics")
	float ImpactSpeed = 0.0f;

	/** Dot product alignment with the ideal strike direction (0.0 to 1.0) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Physics")
	float AngleAlignment = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Physics")
	EHitQuality Quality = EHitQuality::Glancing;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Physics")
	FVector ImpactLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Physics")
	FVector ImpactNormal = FVector::UpVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Physics")
	FVector StrikeDirection = FVector::DownVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Physics")
	TObjectPtr<AActor> HitActor = nullptr;

	/** True when the target that was hit is currently a decoy (penalty target) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Physics")
	bool bIsDecoy = false;
};

UINTERFACE(MinimalAPI, Blueprintable)
class UWhackableInterface : public UInterface
{
	GENERATED_BODY()
};

class VR_WHACK_A_MOLE_API IWhackableInterface
{
	GENERATED_BODY()

public:
	/** Called by UHammerHitComponent when a valid velocity-thresholded strike occurs */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Whack Physics")
	void OnWhacked(const FHitData& HitData);
};
