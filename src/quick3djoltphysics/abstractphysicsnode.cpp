#include "abstractphysicsnode_p.h"
#include "physicssystem_p.h"

#include <Jolt/Physics/PhysicsSystem.h>

QT_BEGIN_NAMESPACE

AbstractPhysicsNode::AbstractPhysicsNode(QQuick3DNode *parent) : QQuick3DNode(parent)
{   
}

AbstractPhysicsNode::~AbstractPhysicsNode()
{
    PhysicsSystem::deregisterPhysicsNode(this);
}

AbstractPhysicsNode::Activation AbstractPhysicsNode::activation() const
{
    return m_activation;
}

void AbstractPhysicsNode::setActivation(Activation activation)
{
    if (m_activation == activation)
        return;

    m_activation = activation;
    emit activationChanged(activation);
}

bool AbstractPhysicsNode::enableDebugDraw() const
{
    return m_enableDebugDraw;
}

void AbstractPhysicsNode::setEnableDebugDraw(bool enableDebugDraw)
{
    if (m_enableDebugDraw == enableDebugDraw)
        return;

    m_enableDebugDraw = enableDebugDraw;
    emit enableDebugDrawChanged(m_enableDebugDraw);
}

QVariant AbstractPhysicsNode::userData() const
{
    return m_userData;
}

void AbstractPhysicsNode::setUserData(const QVariant &userData)
{
    if (m_userData == userData)
        return;

    m_userData = userData;
    emit userDataChanged();
}

void AbstractPhysicsNode::componentComplete()
{
    QQuick3DNode::componentComplete();
    PhysicsSystem::registerPhysicsNode(this);
}

void AbstractPhysicsNode::cleanup() { }

void AbstractPhysicsNode::preSync(float /*deltaTime*/, QHash<QQuick3DNode *, QMatrix4x4> & /*transformCache*/) { }

void AbstractPhysicsNode::sync() { }

void AbstractPhysicsNode::markJoltObjectDirty()
{
    if (m_removed)
        return;

    m_joltObjectDirty = true;
}

void AbstractPhysicsNode::rebuildJoltObjectIfDirty()
{
    if (!m_joltObjectDirty || m_removed || m_jolt == nullptr)
        return;

    m_joltObjectDirty = false;
    updateJoltObject();
}

void AbstractPhysicsNode::init(JPH::PhysicsSystem *jolt, JPH::TempAllocator *tempAllocator)
{
    Q_ASSERT(jolt);
    Q_ASSERT(tempAllocator);

    m_jolt = jolt;
    m_tempAllocator = tempAllocator;
    m_bodyInterface = &jolt->GetBodyInterface();
    m_joltObjectDirty = false;

    updateJoltObject();
}

QT_END_NAMESPACE
