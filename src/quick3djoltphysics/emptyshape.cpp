#include "emptyshape_p.h"

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Collision/Shape/EmptyShape.h>

QT_BEGIN_NAMESPACE

EmptyShape::EmptyShape(QQuick3DNode *parent) : AbstractShape(parent)
{
}

EmptyShape::~EmptyShape() = default;

void EmptyShape::createJoltShape()
{
    m_joltShape = new JPH::EmptyShape();
}

QT_END_NAMESPACE
