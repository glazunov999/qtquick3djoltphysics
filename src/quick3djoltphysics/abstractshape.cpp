#include "abstractshape_p.h"
#include "abstractcompoundshape_p.h"
#include "abstractphysicsmaterial.h"
#include "physicsutils_p.h"

#include <QtQuick3D>

#include <Jolt/Physics/Collision/Shape/ConvexShape.h>
#include <Jolt/Physics/Collision/Shape/DecoratedShape.h>
#include <Jolt/Physics/Collision/Shape/SubShapeID.h>

QT_BEGIN_NAMESPACE

AbstractShape::AbstractShape(QQuick3DNode *parent) : QQuick3DNode(parent)
{
    connect(this, &QQuick3DNode::sceneScaleChanged, this, &AbstractShape::handleSceneScaleChange);
    connect(this, &QQuick3DNode::positionChanged, this, [this] {
        if (isCompoundChild())
            emit transformChanged();
        else
            handleShapeChange();
    });
    connect(this, &QQuick3DNode::rotationChanged, this, [this] {
        if (isCompoundChild())
            emit transformChanged();
        else
            handleShapeChange();
    });
}

AbstractShape::~AbstractShape() = default;

bool AbstractShape::isCompoundChild() const
{
    return qobject_cast<const AbstractCompoundShape *>(parentNode()) != nullptr;
}

QVector3D AbstractShape::physicsScale() const
{
    if (isCompoundChild())
        return QVector3D(1, 1, 1);

    QVector3D result = scale();
    for (const QQuick3DNode *node = parentNode(); node != nullptr; node = node->parentNode()) {
        const QVector3D parentScale = node->scale();
        result = QVector3D(result.x() * parentScale.x(),
                           result.y() * parentScale.y(),
                           result.z() * parentScale.z());
    }
    return result;
}

float AbstractShape::density() const
{
    return m_density;
}

void AbstractShape::setDensity(float density)
{
    if (qFuzzyCompare(m_density, density))
        return;

    m_density = density;
    updateJoltShapeDensity();

    emit densityChanged(m_density);
}

AbstractPhysicsMaterial *AbstractShape::material() const
{
    return m_material;
}

void AbstractShape::setMaterial(AbstractPhysicsMaterial *material)
{
    if (m_material == material)
        return;

    if (m_material != nullptr)
        m_material->disconnect(this);

    m_material = material;

    if (m_material != nullptr) {
        m_materialConnection = QObject::connect(m_material, &AbstractPhysicsMaterial::changed, this,
                                                [this] { handleShapeChange(); });
        QObject::connect(m_material, &QObject::destroyed, this, [this](QObject *obj) {
            if (m_material == obj)
                setMaterial(nullptr);
        });
    }

    emit materialChanged(m_material);
    handleShapeChange();
}

quint64 AbstractShape::userData() const
{
    return m_userData;
}

void AbstractShape::setUserData(quint64 userData)
{
    if (m_userData == userData)
        return;

    m_userData = userData;
    
    JPH::Shape *shape = m_joltShape.GetPtr();
    while (shape != nullptr) {
        shape->SetUserData(m_userData);
        if (shape->GetType() != JPH::EShapeType::Decorated)
            break;
        shape = const_cast<JPH::Shape *>(static_cast<JPH::DecoratedShape *>(shape)->GetInnerShape());
    }

    emit userDataChanged(m_userData);
}

static JPH::SubShapeID toJoltSubShapeID(quint32 subShapeID)
{
    JPH::SubShapeID joltSubShapeID;
    joltSubShapeID.SetValue(subShapeID);
    return joltSubShapeID;
}

AbstractPhysicsMaterial *AbstractShape::getMaterial(quint32 subShapeID) const
{
    if (m_joltShape == nullptr)
        return m_material;

    return AbstractPhysicsMaterial::fromJolt(m_joltShape->GetMaterial(toJoltSubShapeID(subShapeID)));
}

QVector3D AbstractShape::getSurfaceNormal(quint32 subShapeID, const QVector3D &localSurfacePosition) const
{
    if (m_joltShape == nullptr)
        return {};

    return PhysicsUtils::toQtType(m_joltShape->GetSurfaceNormal(toJoltSubShapeID(subShapeID),
                                                                PhysicsUtils::toJoltType(localSurfacePosition)));
}

QList<QVector3D> AbstractShape::getSupportingFace(quint32 subShapeID,
                                                  const QVector3D &direction,
                                                  const QVector3D &scale,
                                                  const QMatrix4x4 &centerOfMassTransform) const
{
    QList<QVector3D> vertices;
    if (m_joltShape == nullptr)
        return vertices;

    JPH::Shape::SupportingFace face;
    m_joltShape->GetSupportingFace(toJoltSubShapeID(subShapeID),
                                   PhysicsUtils::toJoltType(direction),
                                   PhysicsUtils::toJoltType(scale),
                                   PhysicsUtils::toJoltType(centerOfMassTransform),
                                   face);
    vertices.reserve(int(face.size()));
    for (const JPH::Vec3 &vertex : face)
        vertices.append(PhysicsUtils::toQtType(vertex));
    return vertices;
}

quint64 AbstractShape::getSubShapeUserData(quint32 subShapeID) const
{
    if (m_joltShape == nullptr)
        return m_userData;

    return m_joltShape->GetSubShapeUserData(toJoltSubShapeID(subShapeID));
}

const JPH::PhysicsMaterial *AbstractShape::joltMaterial() const
{
    return joltMaterial(m_material);
}

const JPH::PhysicsMaterial *AbstractShape::joltMaterial(const AbstractPhysicsMaterial *material)
{
    return material != nullptr ? material->getJoltMaterial() : nullptr;
}

JPH::Ref<JPH::Shape> AbstractShape::getJoltShape()
{
    if (m_joltShape == nullptr)
        updateJoltShape();

    return m_joltShape;
}

void AbstractShape::updateJoltShape()
{
    m_joltShape = nullptr;
    
    createJoltShape();

    // GetSubShapeUserData goes through a decorated shape (the scale round each one) down to the shape inside it:
    // that one takes the user data too.
    JPH::Shape *shape = m_joltShape.GetPtr();
    while (shape != nullptr) {
        shape->SetUserData(m_userData);
        if (shape->GetType() != JPH::EShapeType::Decorated)
            break;
        shape = const_cast<JPH::Shape *>(static_cast<JPH::DecoratedShape *>(shape)->GetInnerShape());
    }

    updateJoltShapeDensity();
    updateJoltShapeMaterial();
}

void AbstractShape::handleSceneScaleChange()
{
    if (isCompoundChild())
        return;

    const QVector3D newScale = physicsScale();
    if (qFuzzyCompare(newScale, m_prevPhysicsScale))
        return;

    m_prevPhysicsScale = newScale;
    handleShapeChange();
}

void AbstractShape::handleShapeChange()
{
    if (!isComponentComplete())
        return;

    updateJoltShape();
    emit changed();
}

void AbstractShape::componentComplete()
{
    QQuick3DNode::componentComplete();
    m_prevPhysicsScale = physicsScale();
}

static JPH::ConvexShape *getInnerConvexShape(JPH::Shape *shape)
{
    if (!shape)
        return nullptr;

    while (shape->GetType() == JPH::EShapeType::Decorated) {
        auto *decorated = static_cast<JPH::DecoratedShape *>(shape);
        shape = const_cast<JPH::Shape *>(decorated->GetInnerShape());
    }

    if (shape->GetType() == JPH::EShapeType::Convex)
        return static_cast<JPH::ConvexShape *>(shape);

    return nullptr;
}

void AbstractShape::updateJoltShapeDensity()
{
    if (!m_joltShape)
        return;

    auto *convexShape = getInnerConvexShape(m_joltShape.GetPtr());
    if (convexShape)
        convexShape->SetDensity(m_density);
    else if (m_joltShape)
        qWarning() << "AbstractShape::updateJoltShapeDensity: Cannot set density on non-convex shape";
}

void AbstractShape::updateJoltShapeMaterial()
{
    if (m_joltShape == nullptr)
        return;

    auto *convexShape = getInnerConvexShape(m_joltShape.GetPtr());
    if (convexShape)
        convexShape->SetMaterial(joltMaterial());
}

QT_END_NAMESPACE
