#include "convexhullshape_p.h"
#include "physicsmeshutils_p_p.h"
#include "physicsutils_p.h"

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Collision/Shape/ConvexHullShape.h>
#include <Jolt/Physics/Collision/Shape/ScaledShape.h>

QT_BEGIN_NAMESPACE

ConvexHullShape::ConvexHullShape(QQuick3DNode *parent) : MeshShape(parent)
{
}

ConvexHullShape::~ConvexHullShape() = default;

void ConvexHullShape::createJoltShape()
{
    if (m_mesh == nullptr)
        return;

    auto convexHullShapeSettings = m_mesh->convexHullShapeSettings();
    if (!convexHullShapeSettings)
        return;

    convexHullShapeSettings->mMaterial = joltMaterial();

    auto shapeResult = convexHullShapeSettings->Create();
    m_joltShape = shapeResult.Get();
    m_joltShape = new JPH::ScaledShape(m_joltShape, PhysicsUtils::toJoltType(physicsScale()));
}

QT_END_NAMESPACE
