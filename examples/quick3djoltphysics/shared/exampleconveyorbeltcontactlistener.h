#ifndef EXAMPLECONVEYORBELTCONTACTLISTENER_H
#define EXAMPLECONVEYORBELTCONTACTLISTENER_H

#include <QtQuick3DJoltPhysics/abstractcontactlistener.h>
#include <QObject>
#include <QList>
#include <QHash>
#include <QQuaternion>
#include <QVector3D>

class ExampleConveyorBeltContactListener : public AbstractContactListener
{
    Q_OBJECT
    Q_PROPERTY(QList<int> linearBeltIDs READ linearBeltIDs NOTIFY linearBeltIDsChanged)
    Q_PROPERTY(int angularBeltID READ angularBeltID NOTIFY angularBeltIDChanged)
public:
    explicit ExampleConveyorBeltContactListener(QObject *parent = nullptr);

    QList<int> linearBeltIDs() const;
    int angularBeltID() const;

    Q_INVOKABLE void addLinearBelt(int bodyID, const QQuaternion &rotation);
    Q_INVOKABLE void setAngularBelt(int bodyID, const QQuaternion &rotation, const QVector3D &centerOfMass);

signals:
    void linearBeltIDsChanged(const QList<int> &linearBeltIDs);
    void angularBeltIDChanged(int angularBeltID);

public:
    ValidateResult contactValidate(const BodyContact &bodyContact, const QVector3D &baseOffset, const CollideShapeResult &collisionResult) override;
    void contactAdded(const BodyContact &bodyContact, ContactSettings &settings) override;
    void contactPersisted(const BodyContact &bodyContact, ContactSettings &settings) override;
    void contactRemoved(const BodyContact &bodyContact) override;

private:
    void applySurfaceVelocity(const BodyContact &bodyContact, ContactSettings &settings) const;
    QQuaternion beltRotation(quint32 bodyID) const;

    QList<int> m_linearBeltIDs;
    QHash<int, QQuaternion> m_linearBeltRotations;
    int m_angularBeltID = -1;
    QQuaternion m_angularBeltRotation;
    QVector3D m_angularBeltCenterOfMass;
};

#endif // EXAMPLECONVEYORBELTCONTACTLISTENER_H
