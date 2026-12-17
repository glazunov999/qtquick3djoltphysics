#include "triangleresult_p.h"

QT_BEGIN_NAMESPACE

TriangleResult::TriangleResult() = default;

TriangleResult::TriangleResult(const QVector3D &v0, const QVector3D &v1, const QVector3D &v2,
                               AbstractPhysicsBody *body, SoftBody *softBody,
                               AbstractPhysicsMaterial *material)
    : m_vertex0(v0)
    , m_vertex1(v1)
    , m_vertex2(v2)
    , m_body(body)
    , m_softBody(softBody)
    , m_material(material)
{
}

QVector3D TriangleResult::vertex0() const
{
    return m_vertex0;
}

QVector3D TriangleResult::vertex1() const
{
    return m_vertex1;
}

QVector3D TriangleResult::vertex2() const
{
    return m_vertex2;
}

AbstractPhysicsBody *TriangleResult::body() const
{
    return m_body;
}

SoftBody *TriangleResult::softBody() const
{
    return m_softBody;
}

AbstractPhysicsMaterial *TriangleResult::material() const
{
    return m_material;
}

QT_END_NAMESPACE
