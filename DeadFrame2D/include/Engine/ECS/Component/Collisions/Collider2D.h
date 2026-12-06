#pragma once
#include "Data/Components/Collision/PhysicsMaterial.h"
#include "Data/Systems/Physics/FixtureID.h"
#include "DF2D_API.h"
#include "Engine/ECS/Component/Collisions/Abstractions/ContactEventProvider.h"
#include "Engine/ECS/Entity/Component/Handle/ComponentHandle.h"


namespace DF2D::Engine
{
	class Transform;
	class RigidBody2D;


	class DF2D_API Collider2D : public ContactEventProvider
	{
		TYPE_INFO(Collider2D, ContactEventProvider);


	protected:
		Data::FixtureID fixture;

		ComponentHandle<Transform> transform;

		ComponentHandle<RigidBody2D> rigidBody;

		Data::PhysicsMaterial physicsMaterial;


		Collider2D(const Data::PhysicsMaterial& physicsMaterial);

		virtual ~Collider2D() override;


		virtual void RebuildFixture();


		void SearchRigidBody();

		/** @brief Pushes the stored material's config onto the live fixture. */
		void ApplySurface();


	public:
		virtual void Init();

		virtual void Update(float dt);


		bool IsTrigger() const;

		void SetIsTrigger(bool value);

		void SetFriction(float value);

		void SetRestitution(float value);

		void SetFilter(const Data::FilterData& value);


		ComponentHandle<Transform> GetTranform() const;

		const Data::PhysicsMaterial& GetPhysicsMaterial() const;
	};
}