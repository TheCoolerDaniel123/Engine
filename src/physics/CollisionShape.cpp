#include "physics/CollisionShape.h"
#include "physics/BulletConverter.h"

#include <stdexcept>

std::shared_ptr<CollisionShape> CollisionShape::Box(const glm::vec3& halfExtents)
{
	return std::shared_ptr<CollisionShape>(new CollisionShape(std::make_unique<btBoxShape>(ToBt(halfExtents))));
}

std::shared_ptr<CollisionShape> CollisionShape::Sphere(float radius)
{
	return std::shared_ptr<CollisionShape>(new CollisionShape(std::make_unique<btSphereShape>(radius)));
}

std::shared_ptr<CollisionShape> CollisionShape::Capsule(float radius, float cylinderHeight)
{
	return std::shared_ptr<CollisionShape>(new CollisionShape(std::make_unique<btCapsuleShape>(radius, cylinderHeight)));
}

std::shared_ptr<CollisionShape> CollisionShape::Cylinder(const glm::vec3& halfExtents)
{
	return std::shared_ptr<CollisionShape>(new CollisionShape(std::make_unique<btCylinderShape>(ToBt(halfExtents))));
}

std::shared_ptr<CollisionShape> CollisionShape::StaticPlane(const glm::vec3& normal, float constant)
{
	return std::shared_ptr<CollisionShape>(new CollisionShape(std::make_unique<btStaticPlaneShape>(ToBt(normal), constant)));
}

std::shared_ptr<CollisionShape> CollisionShape::Compound(std::vector<Child> children)
{
	auto compound = std::make_unique<btCompoundShape>();
	for (const Child& c : children)
	{
		if (!c.shape) throw std::invalid_argument("CollisionShape::Compound: null child shape");
		compound->addChildShape(btTransform(ToBt(c.rotation), ToBt(c.position)), &c.shape->Native());
	}

	std::shared_ptr<CollisionShape> result(new CollisionShape(std::move(compound)));
	for (Child& c : children) result->keepAlive.push_back(std::move(c.shape));
	return result;
}

std::shared_ptr<CollisionShape> CollisionShape::TriangleMesh(
	std::span<const glm::vec3> positions, std::span<const std::uint32_t> indices, const glm::vec3& scale)
{
	if (indices.empty() || indices.size() % 3 != 0)
		throw std::invalid_argument("CollisionShape::TriangleMesh: index count must be a non-zero multiple of 3");

	auto mesh = std::make_unique<btTriangleMesh>(); //Bullet copies the data
	for (std::size_t i = 0; i < indices.size(); i += 3)
	{
		const std::uint32_t a = indices[i], b = indices[i + 1], c = indices[i + 2];
		if (a >= positions.size() || b >= positions.size() || c >= positions.size())
			throw std::out_of_range("CollisionShape::TriangleMesh: index out of range");
		mesh->addTriangle(ToBt(positions[a]), ToBt(positions[b]), ToBt(positions[c]));
	}

	auto bvh = std::make_unique<btBvhTriangleMeshShape>(mesh.get(), true);
	bvh->setLocalScaling(ToBt(scale));

	std::shared_ptr<CollisionShape> result(new CollisionShape(std::move(bvh)));
	result->mesh = std::move(mesh);
	return result;
}