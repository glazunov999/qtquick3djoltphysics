#include "collidepointresult_p.h"

QT_BEGIN_NAMESPACE

CollidePointResult::CollidePointResult() = default;

CollidePointResult::CollidePointResult(AbstractPhysicsBody *body, SoftBody *softBody, quint32 subShapeID2, AbstractPhysicsMaterial *material)
    : m_body(body)
    , m_softBody(softBody)
    , m_subShapeID2(subShapeID2)
    , m_material(material)
{
}

AbstractPhysicsBody *CollidePointResult::body() const
{
    return m_body;
}

SoftBody *CollidePointResult::softBody() const
{
    return m_softBody;
}

quint32 CollidePointResult::subShapeID2() const
{
    return m_subShapeID2;
}

AbstractPhysicsMaterial *CollidePointResult::material() const
{
    return m_material;
}

QT_END_NAMESPACE
