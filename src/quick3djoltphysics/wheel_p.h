#ifndef WHEEL_P_H
#define WHEEL_P_H

#include <QtQuick3DJoltPhysics/qtquick3djoltphysicsglobal.h>
#include <QtQml/QQmlEngine>

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Vehicle/Wheel.h>
#include <Jolt/Physics/Vehicle/WheeledVehicleController.h>

#include <QList>
#include <QMatrix4x4>
#include <QQuaternion>
#include <QVector3D>

QT_BEGIN_NAMESPACE

class Q_QUICK3DJOLTPHYSICS_EXPORT Wheel : public QObject
{
    Q_OBJECT
    Q_PROPERTY(float angularVelocity READ angularVelocity NOTIFY angularVelocityChanged)
    Q_PROPERTY(float rotationAngle READ rotationAngle NOTIFY rotationAngleChanged)
    Q_PROPERTY(float steerAngle READ steerAngle NOTIFY steerAngleChanged)
    Q_PROPERTY(bool hasContact READ hasContact NOTIFY hasContactChanged)
    Q_PROPERTY(quint32 contactBodyID READ contactBodyID NOTIFY contactBodyIDChanged)
    Q_PROPERTY(quint32 contactSubShapeID READ contactSubShapeID NOTIFY contactSubShapeIDChanged)
    Q_PROPERTY(QVector3D contactPosition READ contactPosition NOTIFY contactPositionChanged)
    Q_PROPERTY(QVector3D contactPointVelocity READ contactPointVelocity NOTIFY contactPointVelocityChanged)
    Q_PROPERTY(QVector3D contactNormal READ contactNormal NOTIFY contactNormalChanged)
    Q_PROPERTY(QVector3D contactLongitudinal READ contactLongitudinal NOTIFY contactLongitudinalChanged)
    Q_PROPERTY(QVector3D contactLateral READ contactLateral NOTIFY contactLateralChanged)
    Q_PROPERTY(float suspensionLength READ suspensionLength NOTIFY suspensionLengthChanged)
    Q_PROPERTY(bool hasHitHardPoint READ hasHitHardPoint NOTIFY hasHitHardPointChanged)
    Q_PROPERTY(float suspensionLambda READ suspensionLambda NOTIFY suspensionLambdaChanged)
    Q_PROPERTY(float longitudinalLambda READ longitudinalLambda NOTIFY longitudinalLambdaChanged)
    Q_PROPERTY(float lateralLambda READ lateralLambda NOTIFY lateralLambdaChanged)
    QML_NAMED_ELEMENT(Wheel)
    QML_UNCREATABLE("Created by VehicleConstraint")
public:
    explicit Wheel(QObject *parent = nullptr);
    ~Wheel() override;

    float angularVelocity() const { return m_angularVelocity; }
    float rotationAngle() const { return m_rotationAngle; }
    float steerAngle() const { return m_steerAngle; }
    bool hasContact() const { return m_hasContact; }
    quint32 contactBodyID() const { return m_contactBodyID; }
    quint32 contactSubShapeID() const { return m_contactSubShapeID; }
    QVector3D contactPosition() const { return m_contactPosition; }
    QVector3D contactPointVelocity() const { return m_contactPointVelocity; }
    QVector3D contactNormal() const { return m_contactNormal; }
    QVector3D contactLongitudinal() const { return m_contactLongitudinal; }
    QVector3D contactLateral() const { return m_contactLateral; }
    float suspensionLength() const { return m_suspensionLength; }
    bool hasHitHardPoint() const { return m_hasHitHardPoint; }
    float suspensionLambda() const { return m_suspensionLambda; }
    float longitudinalLambda() const { return m_longitudinalLambda; }
    float lateralLambda() const { return m_lateralLambda; }

    Q_INVOKABLE QMatrix4x4 getLocalTransform(const QVector3D &wheelRight = QVector3D(0, 1, 0),
                                             const QVector3D &wheelUp = QVector3D(1, 0, 0)) const;
    Q_INVOKABLE QVector3D getLocalPosition(const QVector3D &wheelRight = QVector3D(0, 1, 0),
                                           const QVector3D &wheelUp = QVector3D(1, 0, 0)) const;
    Q_INVOKABLE QQuaternion getLocalRotation(const QVector3D &wheelRight = QVector3D(0, 1, 0),
                                             const QVector3D &wheelUp = QVector3D(1, 0, 0)) const;
    Q_INVOKABLE QList<QVector3D> getLocalBasis() const;
    Q_INVOKABLE QMatrix4x4 getWorldTransform(const QVector3D &wheelRight = QVector3D(0, 1, 0),
                                             const QVector3D &wheelUp = QVector3D(1, 0, 0)) const;
    Q_INVOKABLE QVector3D getWorldPosition(const QVector3D &wheelRight = QVector3D(0, 1, 0),
                                           const QVector3D &wheelUp = QVector3D(1, 0, 0)) const;
    Q_INVOKABLE QQuaternion getWorldRotation(const QVector3D &wheelRight = QVector3D(0, 1, 0),
                                             const QVector3D &wheelUp = QVector3D(1, 0, 0)) const;

signals:
    void angularVelocityChanged(float angularVelocity);
    void rotationAngleChanged(float rotationAngle);
    void steerAngleChanged(float steerAngle);
    void hasContactChanged(bool hasContact);
    void contactBodyIDChanged(quint32 contactBodyID);
    void contactSubShapeIDChanged(quint32 contactSubShapeID);
    void contactPositionChanged(const QVector3D &contactPosition);
    void contactPointVelocityChanged(const QVector3D &contactPointVelocity);
    void contactNormalChanged(const QVector3D &contactNormal);
    void contactLongitudinalChanged(const QVector3D &contactLongitudinal);
    void contactLateralChanged(const QVector3D &contactLateral);
    void suspensionLengthChanged(float suspensionLength);
    void hasHitHardPointChanged(bool hasHitHardPoint);
    void suspensionLambdaChanged(float suspensionLambda);
    void longitudinalLambdaChanged(float longitudinalLambda);
    void lateralLambdaChanged(float lateralLambda);

protected:
    friend class VehicleConstraint;

    virtual void bind(JPH::Wheel *wheel, JPH::VehicleConstraint *constraint, int index);
    virtual void unbind();
    virtual void sync();

    JPH::Wheel *m_wheel = nullptr;
    JPH::VehicleConstraint *m_constraint = nullptr;
    int m_index = -1;

private:
    float m_angularVelocity = 0.0f;
    float m_rotationAngle = 0.0f;
    float m_steerAngle = 0.0f;
    bool m_hasContact = false;
    quint32 m_contactBodyID = 0;
    quint32 m_contactSubShapeID = ~quint32(0);
    QVector3D m_contactPosition;
    QVector3D m_contactPointVelocity;
    QVector3D m_contactNormal;
    QVector3D m_contactLongitudinal;
    QVector3D m_contactLateral;
    float m_suspensionLength = 0.0f;
    bool m_hasHitHardPoint = false;
    float m_suspensionLambda = 0.0f;
    float m_longitudinalLambda = 0.0f;
    float m_lateralLambda = 0.0f;
};

class Q_QUICK3DJOLTPHYSICS_EXPORT WheelWV : public Wheel
{
    Q_OBJECT
    Q_PROPERTY(float longitudinalSlip READ longitudinalSlip NOTIFY longitudinalSlipChanged)
    Q_PROPERTY(float lateralSlip READ lateralSlip NOTIFY lateralSlipChanged)
    Q_PROPERTY(float combinedLongitudinalFriction READ combinedLongitudinalFriction NOTIFY combinedLongitudinalFrictionChanged)
    Q_PROPERTY(float combinedLateralFriction READ combinedLateralFriction NOTIFY combinedLateralFrictionChanged)
    Q_PROPERTY(float brakeImpulse READ brakeImpulse NOTIFY brakeImpulseChanged)
    QML_NAMED_ELEMENT(WheelWV)
    QML_UNCREATABLE("Created by VehicleConstraint")
public:
    explicit WheelWV(QObject *parent = nullptr);
    ~WheelWV() override;

    float longitudinalSlip() const { return m_longitudinalSlip; }
    float lateralSlip() const { return m_lateralSlip; }
    float combinedLongitudinalFriction() const { return m_combinedLongitudinalFriction; }
    float combinedLateralFriction() const { return m_combinedLateralFriction; }
    float brakeImpulse() const { return m_brakeImpulse; }

signals:
    void longitudinalSlipChanged(float longitudinalSlip);
    void lateralSlipChanged(float lateralSlip);
    void combinedLongitudinalFrictionChanged(float combinedLongitudinalFriction);
    void combinedLateralFrictionChanged(float combinedLateralFriction);
    void brakeImpulseChanged(float brakeImpulse);

protected:
    void bind(JPH::Wheel *wheel, JPH::VehicleConstraint *constraint, int index) override;
    void sync() override;

private:
    JPH::WheelWV *m_wheelWV = nullptr;
    float m_longitudinalSlip = 0.0f;
    float m_lateralSlip = 0.0f;
    float m_combinedLongitudinalFriction = 0.0f;
    float m_combinedLateralFriction = 0.0f;
    float m_brakeImpulse = 0.0f;
};

QT_END_NAMESPACE

#endif // WHEEL_P_H
