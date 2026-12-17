#include "exampleconveyorbeltcontactlistener.h"

#include <QtMath>

ExampleConveyorBeltContactListener::ExampleConveyorBeltContactListener(QObject *parent)
    : AbstractContactListener(parent)
{
}

QList<int> ExampleConveyorBeltContactListener::linearBeltIDs() const
{
    return m_linearBeltIDs;
}

int ExampleConveyorBeltContactListener::angularBeltID() const
{
    return m_angularBeltID;
}

void ExampleConveyorBeltContactListener::addLinearBelt(int bodyID, const QQuaternion &rotation)
{
    if (!m_linearBeltIDs.contains(bodyID)) {
        m_linearBeltIDs.append(bodyID);
        emit linearBeltIDsChanged(m_linearBeltIDs);
    }
    m_linearBeltRotations.insert(bodyID, rotation);
}

void ExampleConveyorBeltContactListener::setAngularBelt(int bodyID, const QQuaternion &rotation, const QVector3D &centerOfMass)
{
    if (m_angularBeltID != bodyID) {
        m_angularBeltID = bodyID;
        emit angularBeltIDChanged(m_angularBeltID);
    }
    m_angularBeltRotation = rotation;
    m_angularBeltCenterOfMass = centerOfMass;
}

ExampleConveyorBeltContactListener::ValidateResult ExampleConveyorBeltContactListener::contactValidate(const BodyContact &, const QVector3D &, const CollideShapeResult &)
{
    return ValidateResult::AcceptAllContactsForThisBodyPair;
}

void ExampleConveyorBeltContactListener::contactAdded(const BodyContact &bodyContact, ContactSettings &settings)
{
    applySurfaceVelocity(bodyContact, settings);
}

void ExampleConveyorBeltContactListener::contactPersisted(const BodyContact &bodyContact, ContactSettings &settings)
{
    applySurfaceVelocity(bodyContact, settings);
}

void ExampleConveyorBeltContactListener::contactRemoved(const BodyContact &)
{
}

QQuaternion ExampleConveyorBeltContactListener::beltRotation(quint32 bodyID) const
{
    if (m_angularBeltID >= 0 && bodyID == quint32(m_angularBeltID))
        return m_angularBeltRotation;
    return m_linearBeltRotations.value(int(bodyID));
}

void ExampleConveyorBeltContactListener::applySurfaceVelocity(const BodyContact &bodyContact, ContactSettings &settings) const
{
    const bool body1Linear = m_linearBeltIDs.contains(int(bodyContact.bodyID1));
    const bool body2Linear = m_linearBeltIDs.contains(int(bodyContact.bodyID2));
    if (body1Linear || body2Linear) {
        const QVector3D localSpaceVelocity(0, 0, -10);
        const QVector3D body1LinearSurfaceVelocity = body1Linear ? beltRotation(bodyContact.bodyID1).rotatedVector(localSpaceVelocity) : QVector3D();
        const QVector3D body2LinearSurfaceVelocity = body2Linear ? beltRotation(bodyContact.bodyID2).rotatedVector(localSpaceVelocity) : QVector3D();
        settings.relativeLinearSurfaceVelocity = body2LinearSurfaceVelocity - body1LinearSurfaceVelocity;
    }

    const bool body1Angular = m_angularBeltID >= 0 && bodyContact.bodyID1 == quint32(m_angularBeltID);
    const bool body2Angular = m_angularBeltID >= 0 && bodyContact.bodyID2 == quint32(m_angularBeltID);
    if (body1Angular || body2Angular) {
        const QVector3D localSpaceAngularVelocity(0, qDegreesToRadians(10.0f), 0);
        const QVector3D body1AngularSurfaceVelocity = body1Angular ? m_angularBeltRotation.rotatedVector(localSpaceAngularVelocity) : QVector3D();
        const QVector3D body2AngularSurfaceVelocity = body2Angular ? m_angularBeltRotation.rotatedVector(localSpaceAngularVelocity) : QVector3D();
        const QVector3D body2LinearSurfaceVelocity = body2Angular
            ? QVector3D::crossProduct(body2AngularSurfaceVelocity, -m_angularBeltCenterOfMass)
            : QVector3D();
        settings.relativeLinearSurfaceVelocity = body2LinearSurfaceVelocity;
        settings.relativeAngularSurfaceVelocity = body2AngularSurfaceVelocity - body1AngularSurfaceVelocity;
    }
}
