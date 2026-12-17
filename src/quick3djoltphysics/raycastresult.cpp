#include "raycastresult_p.h"

QT_BEGIN_NAMESPACE

RayCastResult::RayCastResult() = default;

RayCastResult::RayCastResult(AbstractPhysicsBody *body, SoftBody *softBody, const QVector3D &position, const QVector3D &normal, float fraction, quint32 subShapeID2, AbstractPhysicsMaterial *material)
    : m_body(body)
    , m_softBody(softBody)
    , m_position(position)
    , m_normal(normal)
    , m_fraction(fraction)
    , m_subShapeID2(subShapeID2)
    , m_material(material)
{
}

AbstractPhysicsBody *RayCastResult::body() const
{
    return m_body;
}

SoftBody *RayCastResult::softBody() const
{
    return m_softBody;
}

QVector3D RayCastResult::position() const
{
    return m_position;
}

QVector3D RayCastResult::normal() const
{
    return m_normal;
}

float RayCastResult::fraction() const
{
    return m_fraction;
}

quint32 RayCastResult::subShapeID2() const
{
    return m_subShapeID2;
}

AbstractPhysicsMaterial *RayCastResult::material() const
{
    return m_material;
}

QT_END_NAMESPACE
