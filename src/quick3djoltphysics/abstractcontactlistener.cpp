#include "abstractcontactlistener.h"
#include "physicsutils_p.h"
#include "body_p.h"

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Body/Body.h>
#include <Jolt/Physics/Collision/ContactListener.h>
#include <Jolt/Physics/Collision/CollideShape.h>

#include <utility>

QT_BEGIN_NAMESPACE

static inline AbstractContactListener::CollideShapeResult toCollideShapeResultType(const JPH::CollideShapeResult &inCollisionResult)
{
    AbstractContactListener::CollideShapeResult collisionResult;
    collisionResult.contactPointOn1 = PhysicsUtils::toQtType(inCollisionResult.mContactPointOn1);
    collisionResult.contactPointOn2 = PhysicsUtils::toQtType(inCollisionResult.mContactPointOn2);
    collisionResult.penetrationAxis = PhysicsUtils::toQtType(inCollisionResult.mPenetrationAxis);
    collisionResult.penetrationDepth = inCollisionResult.mPenetrationDepth;
    collisionResult.bodyID2 = inCollisionResult.mBodyID2.GetIndexAndSequenceNumber();
    collisionResult.subShapeID1 = inCollisionResult.mSubShapeID1.GetValue();
    collisionResult.subShapeID2 = inCollisionResult.mSubShapeID2.GetValue();

    return collisionResult;
}

static inline AbstractContactListener::ContactManifold toContactManifoldType(const JPH::ContactManifold &inManifold)
{
    AbstractContactListener::ContactManifold manifold;
    manifold.baseOffset = PhysicsUtils::toQtType(inManifold.mBaseOffset);
    manifold.worldSpaceNormal = PhysicsUtils::toQtType(inManifold.mWorldSpaceNormal);
    manifold.penetrationDepth = inManifold.mPenetrationDepth;
    manifold.subShapeID1 = inManifold.mSubShapeID1.GetValue();
    manifold.subShapeID2 = inManifold.mSubShapeID2.GetValue();

    for (const auto &point : inManifold.mRelativeContactPointsOn1)
        manifold.relativeContactPointsOn1.push_back(PhysicsUtils::toQtType(point));

    for (const auto &point : inManifold.mRelativeContactPointsOn2)
        manifold.relativeContactPointsOn2.push_back(PhysicsUtils::toQtType(point));

    return manifold;
}

static inline AbstractContactListener::ContactSettings toContactSettingsType(const JPH::ContactSettings &ioSettings)
{
    AbstractContactListener::ContactSettings settings;
    settings.combinedFriction = ioSettings.mCombinedFriction;
    settings.combinedRestitution = ioSettings.mCombinedRestitution;
    settings.invMassScale1 = ioSettings.mInvMassScale1;
    settings.invInertiaScale1 = ioSettings.mInvInertiaScale1;
    settings.invMassScale2 = ioSettings.mInvMassScale2;
    settings.invInertiaScale2 = ioSettings.mInvInertiaScale2;
    settings.isSensor = ioSettings.mIsSensor;
    settings.relativeLinearSurfaceVelocity = PhysicsUtils::toQtType(ioSettings.mRelativeLinearSurfaceVelocity);
    settings.relativeAngularSurfaceVelocity = PhysicsUtils::toQtType(ioSettings.mRelativeAngularSurfaceVelocity);
    return settings;
}

static inline JPH::ContactSettings toJoltContactSettingsType(const AbstractContactListener::ContactSettings &settings)
{
    JPH::ContactSettings ioSettings;
    ioSettings.mCombinedFriction = settings.combinedFriction;
    ioSettings.mCombinedRestitution = settings.combinedRestitution;
    ioSettings.mInvMassScale1 = settings.invMassScale1;
    ioSettings.mInvInertiaScale1 = settings.invInertiaScale1;
    ioSettings.mInvMassScale2 = settings.invMassScale2;
    ioSettings.mInvInertiaScale2 = settings.invInertiaScale2;
    ioSettings.mIsSensor = settings.isSensor;
    ioSettings.mRelativeLinearSurfaceVelocity = PhysicsUtils::toJoltType(settings.relativeLinearSurfaceVelocity);
    ioSettings.mRelativeAngularSurfaceVelocity = PhysicsUtils::toJoltType(settings.relativeAngularSurfaceVelocity);
    return ioSettings;
}

class ContactListenerImpl : public JPH::ContactListener
{
public:
    ContactListenerImpl(AbstractContactListener *d) : m_d(d) {}

    JPH::ValidateResult OnContactValidate(const JPH::Body &inBody1, const JPH::Body &inBody2, JPH::RVec3Arg inBaseOffset, const JPH::CollideShapeResult &inCollisionResult) override
    {
        auto collisionResult = toCollideShapeResultType(inCollisionResult);

        AbstractContactListener::BodyContact bodyContact;
        bodyContact.bodyID1 = inBody1.GetID().GetIndexAndSequenceNumber();
        bodyContact.bodyID2 = inBody2.GetID().GetIndexAndSequenceNumber();
        bodyContact.subShapeID1 = inCollisionResult.mSubShapeID1.GetValue();
        bodyContact.subShapeID2 = inCollisionResult.mSubShapeID2.GetValue();
        bodyContact.isBodyID1Sensor = inBody1.IsSensor();
        bodyContact.isBodyID2Sensor = inBody2.IsSensor();

        return static_cast<JPH::ValidateResult>(m_d->contactValidate(bodyContact, PhysicsUtils::toQtType(inBaseOffset), collisionResult));
    }

    void OnContactAdded(const JPH::Body &inBody1, const JPH::Body &inBody2, const JPH::ContactManifold &inManifold, JPH::ContactSettings &ioSettings) override
    {
        auto manifold = toContactManifoldType(inManifold);
        auto settings = toContactSettingsType(ioSettings);

        AbstractContactListener::BodyContact bodyContact;
        bodyContact.bodyID1 = inBody1.GetID().GetIndexAndSequenceNumber();
        bodyContact.bodyID2 = inBody2.GetID().GetIndexAndSequenceNumber();
        bodyContact.subShapeID1 = inManifold.mSubShapeID1.GetValue();
        bodyContact.subShapeID2 = inManifold.mSubShapeID2.GetValue();
        bodyContact.isBodyID1Sensor = inBody1.IsSensor();
        bodyContact.isBodyID2Sensor = inBody2.IsSensor();
        bodyContact.manifold = manifold;

        m_d->contactAdded(bodyContact, settings);

        ioSettings = toJoltContactSettingsType(settings);
    }

    void OnContactPersisted(const JPH::Body &inBody1, const JPH::Body &inBody2, const JPH::ContactManifold &inManifold, JPH::ContactSettings &ioSettings) override
    {
        auto manifold = toContactManifoldType(inManifold);
        auto settings = toContactSettingsType(ioSettings);

        AbstractContactListener::BodyContact bodyContact;
        bodyContact.bodyID1 = inBody1.GetID().GetIndexAndSequenceNumber();
        bodyContact.bodyID2 = inBody2.GetID().GetIndexAndSequenceNumber();
        bodyContact.subShapeID1 = inManifold.mSubShapeID1.GetValue();
        bodyContact.subShapeID2 = inManifold.mSubShapeID2.GetValue();
        bodyContact.isBodyID1Sensor = inBody1.IsSensor();
        bodyContact.isBodyID2Sensor = inBody2.IsSensor();
        bodyContact.manifold = manifold;

        m_d->contactPersisted(bodyContact, settings);

        ioSettings = toJoltContactSettingsType(settings);
    }

    void OnContactRemoved(const JPH::SubShapeIDPair &inSubShapePair) override
    {
        AbstractContactListener::BodyContact bodyContact;
        bodyContact.bodyID1 = inSubShapePair.GetBody1ID().GetIndexAndSequenceNumber();
        bodyContact.bodyID2 = inSubShapePair.GetBody2ID().GetIndexAndSequenceNumber();
        bodyContact.subShapeID1 = inSubShapePair.GetSubShapeID1().GetValue();
        bodyContact.subShapeID2 = inSubShapePair.GetSubShapeID2().GetValue();
        bodyContact.isBodyID1Sensor = false;
        bodyContact.isBodyID2Sensor = false;

        m_d->contactRemoved(bodyContact);
    }

private:
    AbstractContactListener *m_d = nullptr;
};

AbstractContactListener::AbstractContactListener(QObject *parent)
    : QObject(parent)
    , m_impl(new ContactListenerImpl(this))
{
}

AbstractContactListener::~AbstractContactListener()
{
    delete m_impl;
    m_impl = nullptr;
}

void AbstractContactListener::registerBodyContact(const BodyContact &bodyContact)
{
    QMutexLocker locker(&m_mutex);
    m_bodyContacts.push_back(bodyContact);
}

void AbstractContactListener::registerEnteredBodyContact(const BodyContact &bodyContact)
{
    QMutexLocker locker(&m_mutex);
    m_enteredBodyContacts.push_back(bodyContact);
}

void AbstractContactListener::registerExitedBodyContact(const BodyContact &bodyContact)
{
    QMutexLocker locker(&m_mutex);
    m_exitedBodyContacts.push_back(bodyContact);
}

JPH::ContactListener *AbstractContactListener::getJoltContactListener() const
{
    return m_impl;
}

QT_END_NAMESPACE
