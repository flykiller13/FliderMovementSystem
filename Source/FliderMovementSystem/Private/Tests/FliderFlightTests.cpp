#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/BoxComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "FliderMovementComponent.h"
#include "FliderPawn.h"
#include "Tests/AutomationCommon.h"

namespace FliderFlightTests
{
	constexpr auto Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;
	constexpr float StepTime = 1.f / 60.f;

	/** An empty world that has begun play and is ticked by hand. */
	struct FFlightWorld : FTestWorldWrapper
	{
		FFlightWorld()
		{
			CreateTestWorld(EWorldType::Game);
			BeginPlayInTestWorld();
		}

		void Tick(int32 Frames = 1)
		{
			for (int32 i = 0; i < Frames; ++i)
			{
				TickTestWorld(StepTime);
			}
		}

		/** A plain actor (not the demo pawn) with the given kind of physics body as root and a movement component. */
		template <typename BodyType, typename SetupType>
		UFliderMovementComponent* SpawnBare(SetupType&& SetUpBody, const FRotator& FlightAxesOffset = FRotator::ZeroRotator)
		{
			AActor* Actor = GetTestWorld()->SpawnActor<AActor>();
			BodyType* Body = NewObject<BodyType>(Actor);
			Body->SetCollisionProfileName("PhysicsActor");
			Body->SetSimulatePhysics(true);
			SetUpBody(*Body);
			Actor->SetRootComponent(Body);
			Body->RegisterComponent();

			UFliderMovementComponent* Movement = NewObject<UFliderMovementComponent>(Actor);
			Movement->FlightAxesOffset = FlightAxesOffset;
			Movement->RegisterComponent();
			return Movement;
		}
	};

	struct FSample
	{
		FVector Location;
		FVector Velocity;
		FRotator Rotation;
	};

	// Flight of the original demo pawn (forces inside AFliderPawn, before the movement component existed), sampled
	// every 2 seconds while playing the script in TestFlight. The component has to reproduce it.
	const FSample PoweredFlight[] =
	{
		{{4304.182, -47.928, -271.372}, {2232.064, -109.712, -286.400}, {-3.233620, -0.093823, -41.007037}},
		{{6656.644, -2481.023, 791.966}, {-141.596, -1891.183, 939.253}, {33.446583, -95.131426, -88.213331}},
		{{6196.936, -5428.993, 3488.387}, {-224.143, -1151.440, 1667.233}, {60.393087, -101.435236, -92.957172}},
		{{5700.862, -8025.414, 6623.867}, {-271.919, -1456.543, 1442.768}, {49.833791, -100.829811, -92.462711}},
	};
	const FSample UnpoweredFlight[] =
	{
		{{1378.166, 0, -199.279}, {395.250, 0, -119.172}, {-3.560435, 0, 0}},
		{{2068.931, 0, -465.590}, {335.860, 0, -148.443}, {-8.838379, 0, 0}},
		{{2799.782, 0, -805.845}, {401.100, 0, -194.723}, {-14.097926, 0, 0}},
		{{3675.285, 0, -1254.938}, {470.621, 0, -255.262}, {-19.119817, 0, 0}},
	};

	void TestFlight(FAutomationTestBase& Test, const TCHAR* Name, FFlightWorld& World, UFliderMovementComponent& Movement, bool bPowered)
	{
		UPrimitiveComponent* Body = Movement.GetPhysicsTarget();
		Body->SetPhysicsLinearVelocity(FVector(1500, 0, 0));
		const FVector StartCenter = Body->GetCenterOfMass();

		for (int32 Frame = 0; Frame < 480; ++Frame)
		{
			const float Time = Frame / 60.f;
			Movement.ApplyThrottle(bPowered ? 0.5f : 0.f);
			if (bPowered)
			{
				if (Time >= 1.f && Time < 1.3f)
				{
					Movement.Roll(1.f);
				}
				if (Time >= 2.f && Time < 3.f)
				{
					Movement.Pitch(-1.f);
				}
				if (Time >= 4.f && Time < 4.5f)
				{
					Movement.Yaw(1.f);
				}
			}
			World.Tick();

			if ((Frame + 1) % 120 == 0)
			{
				const FSample& Expected = (bPowered ? PoweredFlight : UnpoweredFlight)[Frame / 120];
				const FString What = FString::Printf(TEXT("%s at %d s: "), Name, (Frame + 1) / 60);
				Test.TestEqual(What + TEXT("location"), Body->GetCenterOfMass() - StartCenter, Expected.Location, 5.f);
				Test.TestEqual(What + TEXT("velocity"), Movement.GetFlightVelocity(), Expected.Velocity, 2.f);
				const float AngleOff = FMath::RadiansToDegrees(Movement.GetFlightRotation().AngularDistance(Expected.Rotation.Quaternion()));
				Test.TestTrue(What + FString::Printf(TEXT("rotation is within 0.5 degrees (off by %.3f)"), AngleOff), AngleOff < 0.5f);
			}
		}
	}

	UStaticMesh* LoadFliderMesh()
	{
		return LoadObject<UStaticMesh>(nullptr, TEXT("/FliderMovementSystem/SM_Flider_V2.SM_Flider_V2"));
	}

	/** The mesh as the demo shows it: 0.4 scale, turned so its nose (+Y in the mesh) points along world X. */
	void SetUpMeshBody(UStaticMeshComponent& Mesh)
	{
		Mesh.SetStaticMesh(LoadFliderMesh());
		Mesh.SetRelativeScale3D(FVector(0.4f));
		Mesh.SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	}
	const FRotator MeshAxesOffset(0.f, 90.f, 0.f);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFliderDemoPawnFeelTest, "FliderMovementSystem.Flight.DemoPawnFliesAsBefore", FliderFlightTests::Flags)
bool FFliderDemoPawnFeelTest::RunTest(const FString& Parameters)
{
	for (const bool bPowered : {true, false})
	{
		FliderFlightTests::FFlightWorld World;
		AFliderPawn* Pawn = World.GetTestWorld()->SpawnActor<AFliderPawn>();
		Pawn->FlightMovement->UnpoweredGravityScale = 1.f; // The original pawn had no extra gravity without thrust
		TestTrue("The component flies the pawn's sphere", Pawn->FlightMovement->GetPhysicsTarget() == Pawn->Sphere);
		FliderFlightTests::TestFlight(*this, bPowered ? TEXT("Powered") : TEXT("Unpowered"), World, *Pawn->FlightMovement, bPowered);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFliderBareActorTest, "FliderMovementSystem.Flight.BareActorFliesLikeDemoPawn", FliderFlightTests::Flags)
bool FFliderBareActorTest::RunTest(const FString& Parameters)
{
	// A long, heavy box: nothing about its shape, mass or inertia matches the demo sphere.
	FliderFlightTests::FFlightWorld World;
	UFliderMovementComponent* Movement = World.SpawnBare<UBoxComponent>([](UBoxComponent& Box)
	{
		Box.SetBoxExtent(FVector(150.f, 40.f, 10.f));
		Box.SetMassOverrideInKg(NAME_None, 750.f);
	});
	FliderFlightTests::TestFlight(*this, TEXT("Heavy box"), World, *Movement, true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFliderMeshBodyTest, "FliderMovementSystem.Flight.MeshBodyFliesLikeDemoPawn", FliderFlightTests::Flags)
bool FFliderMeshBodyTest::RunTest(const FString& Parameters)
{
	if (!TestNotNull("Flider mesh", FliderFlightTests::LoadFliderMesh()))
	{
		return false;
	}
	FliderFlightTests::FFlightWorld World;
	UFliderMovementComponent* Movement = World.SpawnBare<UStaticMeshComponent>(FliderFlightTests::SetUpMeshBody, FliderFlightTests::MeshAxesOffset);
	FliderFlightTests::TestFlight(*this, TEXT("Mesh body"), World, *Movement, true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFliderMeshNoseTest, "FliderMovementSystem.Physics.MeshBodyHitsWithNose", FliderFlightTests::Flags)
bool FFliderMeshNoseTest::RunTest(const FString& Parameters)
{
	// Flies straight at a wall. The furthest the body's origin gets is how far the nose reaches in front of it.
	auto DistanceToWall = [](FliderFlightTests::FFlightWorld& World, UFliderMovementComponent& Movement)
	{
		constexpr float WallFace = 500.f;
		AActor* Wall = World.GetTestWorld()->SpawnActor<AActor>();
		UBoxComponent* Box = NewObject<UBoxComponent>(Wall);
		Box->SetBoxExtent(FVector(100.f, 2000.f, 2000.f));
		Box->SetCollisionProfileName("BlockAll");
		Box->SetWorldLocation(FVector(WallFace + 100.f, 0.f, 0.f));
		Wall->SetRootComponent(Box);
		Box->RegisterComponent();

		Movement.Gravity = 0.f;
		Movement.GetPhysicsTarget()->SetPhysicsLinearVelocity(FVector(300.f, 0.f, 0.f));
		double Furthest = 0.0;
		for (int32 i = 0; i < 180; ++i)
		{
			World.Tick();
			Furthest = FMath::Max(Furthest, Movement.GetPhysicsTarget()->GetComponentLocation().X);
		}
		return static_cast<float>(WallFace - Furthest);
	};

	FliderFlightTests::FFlightWorld SphereWorld;
	AFliderPawn* Pawn = SphereWorld.GetTestWorld()->SpawnActor<AFliderPawn>();
	const float SphereReach = DistanceToWall(SphereWorld, *Pawn->FlightMovement);

	FliderFlightTests::FFlightWorld MeshWorld;
	UFliderMovementComponent* Movement = MeshWorld.SpawnBare<UStaticMeshComponent>(FliderFlightTests::SetUpMeshBody, FliderFlightTests::MeshAxesOffset);
	const float MeshReach = DistanceToWall(MeshWorld, *Movement);

	// The visible nose is 60.6 cm in front of the origin at this scale.
	AddInfo(FString::Printf(TEXT("Stops at: sphere %.1f cm, mesh %.1f cm"), SphereReach, MeshReach));
	TestTrue("The sphere lets the nose through", SphereReach < 40.f);
	TestTrue("The mesh stops within 6 cm of its visible nose", MeshReach > 54.6f && MeshReach < 66.6f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFliderUnpoweredFallTest, "FliderMovementSystem.Flight.FallsWithoutThrust", FliderFlightTests::Flags)
bool FFliderUnpoweredFallTest::RunTest(const FString& Parameters)
{
	// Level flight at cruise speed, then no thrust: from the player letting go, or from a cut while still asking for it.
	for (const bool bCutByLimit : {false, true})
	{
		FliderFlightTests::FFlightWorld World;
		UFliderMovementComponent* Movement = World.GetTestWorld()->SpawnActor<AFliderPawn>()->FlightMovement;
		Movement->GetPhysicsTarget()->SetPhysicsLinearVelocity(FVector(1500.f, 0.f, 0.f));
		Movement->SetThrottleLimit(bCutByLimit ? 0.f : 1.f);
		for (int32 i = 0; i < 300; ++i)
		{
			Movement->ApplyThrottle(bCutByLimit ? 1.f : 0.f);
			World.Tick();
		}
		const double SinkRate = -Movement->GetFlightVelocity().Z;
		const double Lost = -Movement->GetPhysicsTarget()->GetComponentLocation().Z;
		AddInfo(FString::Printf(TEXT("FALL after 5 s: sinking %.0f cm/s, lost %.0f cm"), SinkRate, Lost));
		// The original model sank at about 170 cm/s here.
		TestTrue(FString::Printf(TEXT("Sinks faster than 600 cm/s after 5 s (%.0f)"), SinkRate), SinkRate > 600.0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFliderThrustLevelTest, "FliderMovementSystem.Thrust.LevelLimitAndEvent", FliderFlightTests::Flags)
bool FFliderThrustLevelTest::RunTest(const FString& Parameters)
{
	FliderFlightTests::FFlightWorld World;
	UFliderMovementComponent* Movement = World.GetTestWorld()->SpawnActor<AFliderPawn>()->FlightMovement;

	// Any UFUNCTION taking a float can listen; another component's limit then holds the last level broadcast.
	UFliderMovementComponent* Listener = NewObject<UFliderMovementComponent>();
	Movement->OnThrustApplied.AddDynamic(Listener, &UFliderMovementComponent::SetThrottleLimit);

	TestEqual("No thrust at the start", Movement->GetThrustLevel(), 0.f);
	Movement->ApplyThrottle(0.4f);
	TestEqual("Level is the throttle applied", Movement->GetThrustLevel(), 0.4f);
	TestEqual("Event reports it", Listener->GetThrottleLimit(), 0.4f);
	Movement->ApplyThrottle(0.6f);
	TestEqual("Event fires on each application", Listener->GetThrottleLimit(), 0.6f);
	Movement->ApplyThrottle(3.f);
	TestEqual("Level is capped at 1", Movement->GetThrustLevel(), 1.f);
	Movement->ApplyThrottle(-1.f);
	TestEqual("Level does not go below 0", Movement->GetThrustLevel(), 0.f);

	Movement->SetThrottleLimit(0.5f);
	Movement->ApplyThrottle(1.f);
	TestEqual("Limit caps the level", Movement->GetThrustLevel(), 0.5f);
	World.Tick();
	TestEqual("Level holds through the frame it was applied in", Movement->GetThrustLevel(), 0.5f);
	World.Tick();
	TestEqual("Level drops when throttle is no longer applied", Movement->GetThrustLevel(), 0.f);

	Movement->SetThrottleLimit(0.f);
	TestFalse("A limit of 0 cuts thrust", Movement->CanApplyThrust());
	const double SpeedBefore = Movement->GetFlightVelocity().X;
	Movement->ApplyThrottle(1.f);
	World.Tick();
	TestTrue("Cut thrust does not accelerate", Movement->GetFlightVelocity().X <= SpeedBefore);
	TestEqual("Event reports 0 while cut", Listener->GetThrottleLimit(), 0.f);

	Movement->SetThrottleLimit(1.f);
	TestTrue("Restoring the limit restores thrust", Movement->CanApplyThrust());
	Movement->GetPhysicsTarget()->SetSimulatePhysics(false);
	Movement->ApplyThrottle(1.f);
	TestEqual("No thrust without a simulating body", Movement->GetThrustLevel(), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFliderPhysicsTargetTest, "FliderMovementSystem.Physics.TargetCanBeSwapped", FliderFlightTests::Flags)
bool FFliderPhysicsTargetTest::RunTest(const FString& Parameters)
{
	FliderFlightTests::FFlightWorld World;
	AFliderPawn* Pawn = World.GetTestWorld()->SpawnActor<AFliderPawn>();

	UBoxComponent* Box = NewObject<UBoxComponent>(Pawn);
	Box->SetCollisionProfileName("PhysicsActor");
	Box->SetSimulatePhysics(true);
	Box->SetWorldLocation(FVector(0.f, 0.f, 1000.f));
	Box->RegisterComponent();
	Pawn->FlightMovement->SetPhysicsTarget(Box);
	TestFalse("Engine gravity is off on the new target", Box->IsGravityEnabled());

	const FVector SphereBefore = Pawn->Sphere->GetPhysicsLinearVelocity();
	Pawn->FlightMovement->ApplyThrottle(1.f);
	World.Tick();
	TestTrue("The new target is flown", Box->GetPhysicsLinearVelocity().X > 100.0);
	TestEqual("The old target is left alone", Pawn->Sphere->GetPhysicsLinearVelocity(), SphereBefore, 0.1f);

	Pawn->FlightMovement->SetPhysicsTarget(nullptr);
	TestTrue("Null goes back to the root", Pawn->FlightMovement->GetPhysicsTarget() == Pawn->Sphere);
	return true;
}

#endif
