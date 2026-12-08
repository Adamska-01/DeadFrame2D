#include "Core/Context/Systems/Coroutines/CoroutineScheduler.h"
#include "Core/Context/Systems/Physics/PhysicsEngine2D.h"
#include "Engine/ECS/Component/Physics/RigidBody2D.h"
#include "Engine/ECS/Entity/Component/Storage/ComponentBucket.h"
#include "Mocks/Context/Systems/Physics/FakeContactProvider.h"
#include "Mocks/Context/Systems/Physics/MockPhysicsBackend.h"
#include "Mocks/Engine/ECS/Entity/FakeSceneHandleProvider.h"
#include "Mocks/Engine/ECS/Entity/TestGameObject.h"
#include "Mocks/Services/Time/MockTimeProvider.h"
#include <doctest.h>


using namespace DF2D::Core;
using namespace DF2D::Data;
using namespace DF2D::Engine;
using namespace DF2D::Models;


static PhysicsConfig MakePhysicsConfig()
{
	auto config = PhysicsConfig
	{
		.gravityX = 0.0f,
		.gravityY = 9.81f,
		.velocityIterations = 6,
		.positionIterations = 2,
		.pixelPerMeter = 40.0f,
		.meterPerPixel = 1.0f / 40.0f,
		.debugDrawEnabled = true
	};

	return config;
}


static CollisionMasks MakeCollisionMasks()
{
	return CollisionMasks
	{
		.categories =
		{
			NamedBitflag{ .name = "DEFAULT", .value = 1 },
			NamedBitflag{ .name = "AUDIO", .value = 2 },
			NamedBitflag{ .name = "ALL", .value = 65535 }
		}
	};
}


static std::unique_ptr<PhysicsEngine2D> MakePhysicsEngine(MockPhysicsBackend*& outMock)
{
	auto mock = std::make_unique<MockPhysicsBackend>();
	outMock = mock.get();

	return std::make_unique<PhysicsEngine2D>(MakePhysicsConfig(), MakeCollisionMasks(), std::move(mock));
}


// Providers live in a real ComponentBucket so their ComponentHandles are valid
static ComponentHandle<FakeContactProvider> MakeProvider(std::shared_ptr<ComponentBucket>& bucket)
{
	if (bucket == nullptr)
		bucket = std::make_shared<ComponentBucket>();

	return bucket->AddComponent<FakeContactProvider>(ObjectHandle<GameObject>{});
}


namespace
{
	/** @brief An engine over a mock backend, plus a scene to hang rigid bodies in. */
	struct PhysicsWorld
	{
		// Declared before the scene, so it outlives the bodies that destroy themselves through it
		MockPhysicsBackend* mock = nullptr;

		std::unique_ptr<PhysicsEngine2D> physicsEngine = MakePhysicsEngine(mock);

		MockTimeProvider timeProvider;

		CoroutineScheduler coroutineScheduler{ &timeProvider };

		std::shared_ptr<FakeSceneHandleProvider> scene = std::make_shared<FakeSceneHandleProvider>();


		PhysicsWorld()
		{
			scene->SetCoreContext(CoreContext
				{
					.coroutineScheduler = &coroutineScheduler,
					.physicsEngine = physicsEngine.get()
				});
		}


		ComponentHandle<RigidBody2D> AddBody()
		{
			auto owner = scene->Create<TestGameObject>();

			auto body = owner->AddComponent<RigidBody2D>(BodyDefinition2D{});
			body->Init();

			return body;
		}
	};
}


TEST_SUITE_BEGIN("PhysicsEngine2D");


TEST_CASE("Constructor registers itself as the backend's contact sink")
{
	MockPhysicsBackend* mock = nullptr;
	auto physicsEngine = MakePhysicsEngine(mock);

	CHECK(mock->sink != nullptr);
}


TEST_CASE("EndUpdate steps the backend with the configured iterations")
{
	MockPhysicsBackend* mock = nullptr;
	auto physicsEngine = MakePhysicsEngine(mock);

	ICoreSystem* system = physicsEngine.get();

	auto deltaTime = 0.016f;

	system->EndUpdate(deltaTime);

	CHECK(mock->stepCount == 1);
	CHECK(mock->lastStepDeltaTime == doctest::Approx(deltaTime));
	CHECK(mock->lastVelocityIterations == 6);
	CHECK(mock->lastPositionIterations == 2);
}


TEST_CASE("BeginFrame and PreUpdate are safe no-ops")
{
	MockPhysicsBackend* mock = nullptr;
	auto physicsEngine = MakePhysicsEngine(mock);

	ICoreSystem* system = physicsEngine.get();

	system->BeginFrame();
	system->PreUpdate(0.016f);

	CHECK(mock->stepCount == 0);
	CHECK(mock->debugDrawCount == 0);
}


TEST_CASE("GetGravity reflects the configuration")
{
	MockPhysicsBackend* mock = nullptr;
	auto physicsEngine = MakePhysicsEngine(mock);
	auto config = MakePhysicsConfig();

	auto gravity = physicsEngine->GetGravity();

	CHECK(gravity.x == doctest::Approx(config.gravityX));
	CHECK(gravity.y == doctest::Approx(config.gravityY));
}


TEST_CASE("SetGravity delegates to the backend and updates the configuration")
{
	MockPhysicsBackend* mock = nullptr;
	auto physicsEngine = MakePhysicsEngine(mock);

	auto newGravity = Vector2F(1.0f, -5.0f);

	physicsEngine->SetGravity(newGravity);

	CHECK(mock->setGravityCount == 1);
	CHECK(mock->lastGravity.x == doctest::Approx(newGravity.x));
	CHECK(mock->lastGravity.y == doctest::Approx(newGravity.y));

	auto gravity = physicsEngine->GetGravity();

	CHECK(gravity.x == doctest::Approx(newGravity.x));
	CHECK(gravity.y == doctest::Approx(newGravity.y));
}


// The body and fixture API is private to the components that own physics objects, so the engine's
// handling of it is observed the way a game would reach it: through RigidBody2D, with the backend mocked.


TEST_CASE("A fixture is forwarded to the backend for its body, material included")
{
	PhysicsWorld world;
	auto body = world.AddBody();

	auto physicsMaterial = PhysicsMaterial
	{
		.friction = 0.7f,
		.isSensor = true
	};

	std::shared_ptr<ComponentBucket> bucket;

	auto fixture = body->CreateFixture(physicsMaterial, MakeProvider(bucket));

	CHECK(fixture == 1);
	CHECK(world.mock->lastFixtureBody == world.mock->createdBodies.back());
	CHECK(world.mock->lastPhysicsMaterial.friction == doctest::Approx(physicsMaterial.friction));
	CHECK(world.mock->lastPhysicsMaterial.isSensor == physicsMaterial.isSensor);
}


TEST_CASE("A body the backend failed to create gets no fixtures and is never destroyed")
{
	PhysicsWorld world;
	world.mock->createBodyFails = true;

	auto owner = world.scene->Create<TestGameObject>();
	auto body = owner->AddComponent<RigidBody2D>(BodyDefinition2D{});
	body->Init();

	std::shared_ptr<ComponentBucket> bucket;

	CHECK(body->CreateFixture(PhysicsMaterial{}, MakeProvider(bucket)) == 0);
	CHECK(world.mock->createdFixtures.empty());

	owner->RemoveComponent(body);

	CHECK(world.mock->destroyedBodies.empty());
}


TEST_CASE("A fixture the backend failed to create is reported as id 0")
{
	PhysicsWorld world;
	auto body = world.AddBody();

	world.mock->createFixtureFails = true;

	std::shared_ptr<ComponentBucket> bucket;

	CHECK(body->CreateFixture(PhysicsMaterial{}, MakeProvider(bucket)) == 0);
}


TEST_CASE("Contact begin routes mirrored collision info to both providers")
{
	PhysicsWorld world;
	auto body = world.AddBody();

	std::shared_ptr<ComponentBucket> bucket;
	auto providerA = MakeProvider(bucket);
	auto providerB = MakeProvider(bucket);

	auto fixtureA = body->CreateFixture(PhysicsMaterial{}, providerA);
	auto fixtureB = body->CreateFixture(PhysicsMaterial{}, providerB);

	world.mock->sink->OnContactBegin(fixtureA, fixtureB, Vector2F(10.0f, 20.0f), Vector2F(0.0f, 1.0f));

	REQUIRE(providerA->enterInfos.size() == 1);
	REQUIRE(providerB->enterInfos.size() == 1);

	CHECK(providerA->enterInfos[0].contactPoint.x == doctest::Approx(10.0f));
	CHECK(providerA->enterInfos[0].contactPoint.y == doctest::Approx(20.0f));
	CHECK(providerA->enterInfos[0].normal.x == doctest::Approx(0.0f));
	CHECK(providerA->enterInfos[0].normal.y == doctest::Approx(1.0f));

	// The second provider receives the same contact point with a negated normal
	CHECK(providerB->enterInfos[0].contactPoint.x == doctest::Approx(10.0f));
	CHECK(providerB->enterInfos[0].contactPoint.y == doctest::Approx(20.0f));
	CHECK(providerB->enterInfos[0].normal.x == doctest::Approx(0.0f));
	CHECK(providerB->enterInfos[0].normal.y == doctest::Approx(-1.0f));
}


TEST_CASE("Contact end routes zeroed collision info to both providers")
{
	PhysicsWorld world;
	auto body = world.AddBody();

	std::shared_ptr<ComponentBucket> bucket;
	auto providerA = MakeProvider(bucket);
	auto providerB = MakeProvider(bucket);

	auto fixtureA = body->CreateFixture(PhysicsMaterial{}, providerA);
	auto fixtureB = body->CreateFixture(PhysicsMaterial{}, providerB);

	world.mock->sink->OnContactEnd(fixtureA, fixtureB);

	REQUIRE(providerA->exitInfos.size() == 1);
	REQUIRE(providerB->exitInfos.size() == 1);

	CHECK(providerA->exitInfos[0].contactPoint.x == doctest::Approx(0.0f));
	CHECK(providerA->exitInfos[0].contactPoint.y == doctest::Approx(0.0f));
	CHECK(providerA->exitInfos[0].normal.x == doctest::Approx(0.0f));
	CHECK(providerA->exitInfos[0].normal.y == doctest::Approx(0.0f));
}


TEST_CASE("Contacts with unknown fixture ids are ignored")
{
	PhysicsWorld world;
	auto body = world.AddBody();

	std::shared_ptr<ComponentBucket> bucket;
	auto provider = MakeProvider(bucket);

	auto fixture = body->CreateFixture(PhysicsMaterial{}, provider);

	world.mock->sink->OnContactBegin(fixture, 999, Vector2F(1.0f, 1.0f), Vector2F(0.0f, 1.0f));
	world.mock->sink->OnContactEnd(999, fixture);

	CHECK(provider->enterInfos.empty());
	CHECK(provider->exitInfos.empty());
}


TEST_CASE("Contacts involving a destroyed provider are skipped")
{
	PhysicsWorld world;
	auto body = world.AddBody();

	std::shared_ptr<ComponentBucket> bucket;
	auto providerA = MakeProvider(bucket);
	auto providerB = MakeProvider(bucket);

	auto fixtureA = body->CreateFixture(PhysicsMaterial{}, providerA);
	auto fixtureB = body->CreateFixture(PhysicsMaterial{}, providerB);

	// The provider component dies while its fixture record still exists
	bucket->RemoveComponent(providerA);

	world.mock->sink->OnContactBegin(fixtureA, fixtureB, Vector2F(1.0f, 1.0f), Vector2F(0.0f, 1.0f));
	world.mock->sink->OnContactEnd(fixtureA, fixtureB);

	// The stale handle resolves to null, so neither side is invoked and nothing crashes
	CHECK(providerB->enterInfos.empty());
	CHECK(providerB->exitInfos.empty());
}


TEST_CASE("Destroying a fixture purges its record before the backend call")
{
	PhysicsWorld world;
	auto body = world.AddBody();

	std::shared_ptr<ComponentBucket> bucket;
	auto providerA = MakeProvider(bucket);
	auto providerB = MakeProvider(bucket);

	auto fixtureA = body->CreateFixture(PhysicsMaterial{}, providerA);
	auto fixtureB = body->CreateFixture(PhysicsMaterial{}, providerB);

	// Emulate Box2D firing an end contact for the dying fixture during destruction
	world.mock->destroyFixtureFiresEndContact = true;
	world.mock->endContactOtherFixture = fixtureB;

	body->DestroyFixture(fixtureA);

	CHECK(world.mock->destroyedFixtures.size() == 1);
	CHECK(world.mock->destroyedFixtures[0] == fixtureA);

	// The record was purged before the backend call, so no provider is invoked
	CHECK(providerA->exitInfos.empty());
	CHECK(providerB->exitInfos.empty());
}


TEST_CASE("Destroying fixture id 0 does not reach the backend")
{
	PhysicsWorld world;
	auto body = world.AddBody();

	body->DestroyFixture(0);

	CHECK(world.mock->destroyedFixtures.empty());
}


TEST_CASE("Destroying a body purges all fixture records belonging to it")
{
	PhysicsWorld world;

	auto ownerA = world.scene->Create<TestGameObject>();
	auto bodyA = ownerA->AddComponent<RigidBody2D>(BodyDefinition2D{});
	bodyA->Init();

	auto bodyB = world.AddBody();

	std::shared_ptr<ComponentBucket> bucket;
	auto providerA = MakeProvider(bucket);
	auto providerB = MakeProvider(bucket);
	auto providerC = MakeProvider(bucket);

	auto fixtureA = bodyA->CreateFixture(PhysicsMaterial{}, providerA);
	auto fixtureB = bodyA->CreateFixture(PhysicsMaterial{}, providerB);
	auto fixtureC = bodyB->CreateFixture(PhysicsMaterial{}, providerC);

	ownerA->RemoveComponent(bodyA);

	// Contacts referencing the destroyed body's fixtures are now ignored
	world.mock->sink->OnContactBegin(fixtureA, fixtureC, Vector2F(1.0f, 1.0f), Vector2F(0.0f, 1.0f));
	world.mock->sink->OnContactEnd(fixtureB, fixtureC);

	CHECK(providerA->enterInfos.empty());
	CHECK(providerB->exitInfos.empty());
	CHECK(providerC->enterInfos.empty());
	CHECK(providerC->exitInfos.empty());

	// The surviving body's fixture still routes contacts against other live fixtures
	auto fixtureD = bodyB->CreateFixture(PhysicsMaterial{}, providerA);

	world.mock->sink->OnContactBegin(fixtureC, fixtureD, Vector2F(2.0f, 2.0f), Vector2F(1.0f, 0.0f));

	CHECK(providerC->enterInfos.size() == 1);
	CHECK(providerA->enterInfos.size() == 1);
}


TEST_CASE("GetCollisionMasks exposes the injected masks")
{
	MockPhysicsBackend* mock = nullptr;
	auto physicsEngine = MakePhysicsEngine(mock);

	CHECK(physicsEngine->GetCollisionMasks().GetMaskFlagByName("DEFAULT") == 1);
	CHECK(physicsEngine->GetCollisionMasks().GetMaskFlagByName("AUDIO") == 2);
	CHECK(physicsEngine->GetCollisionMasks().GetMaskFlagByName("ALL") == 65535);
	CHECK(physicsEngine->GetCollisionMasks().GetMaskFlagByName("MISSING") == 0);
}


TEST_CASE("GetPhysicsConfig exposes the injected configuration")
{
	MockPhysicsBackend* mock = nullptr;
	auto physicsEngine = MakePhysicsEngine(mock);

	CHECK(physicsEngine->GetPhysicsConfig().velocityIterations == 6);
	CHECK(physicsEngine->GetPhysicsConfig().positionIterations == 2);
	CHECK(physicsEngine->GetPhysicsConfig().pixelPerMeter == doctest::Approx(40.0f));
	CHECK(physicsEngine->GetPhysicsConfig().debugDrawEnabled == true);
}


TEST_CASE("EndDraw delegates debug drawing to the backend")
{
	MockPhysicsBackend* mock = nullptr;
	auto physicsEngine = MakePhysicsEngine(mock);

	ICoreSystem* system = physicsEngine.get();

	system->EndDraw();

	CHECK(mock->debugDrawCount == 1);
	CHECK(mock->lastDebugDrawTarget != nullptr);
}


TEST_CASE("SetDebugDrawEnabled false suppresses debug drawing")
{
	MockPhysicsBackend* mock = nullptr;
	auto physicsEngine = MakePhysicsEngine(mock);

	physicsEngine->SetDebugDrawEnabled(false);

	ICoreSystem* system = physicsEngine.get();

	system->EndDraw();

	CHECK(mock->debugDrawCount == 0);
	CHECK(physicsEngine->GetPhysicsConfig().debugDrawEnabled == false);
}


TEST_CASE("Config can disable debug drawing at startup")
{
	auto mock = std::make_unique<MockPhysicsBackend>();
	auto* mockPtr = mock.get();

	auto config = MakePhysicsConfig();
	config.debugDrawEnabled = false;

	auto physicsEngine = std::make_unique<PhysicsEngine2D>(config, MakeCollisionMasks(), std::move(mock));

	ICoreSystem* system = physicsEngine.get();

	system->EndDraw();

	CHECK(mockPtr->debugDrawCount == 0);

	// Runtime override still wins over the configured default
	physicsEngine->SetDebugDrawEnabled(true);

	system->EndDraw();

	CHECK(mockPtr->debugDrawCount == 1);
}


TEST_SUITE_END();
