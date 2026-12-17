#ifndef WHEELSETTINGS_P_H
#define WHEELSETTINGS_P_H

#include "linearcurve_p.h"
#include "springsettings_p.h"

#include <QtQuick3DJoltPhysics/qtquick3djoltphysicsglobal.h>
#include <QtQml/QQmlEngine>

#include <Jolt/Jolt.h>
#include <Jolt/Core/Reference.h>
#include <Jolt/Physics/Vehicle/Wheel.h>
#include <Jolt/Physics/Vehicle/WheeledVehicleController.h>

#include <QVector3D>

QT_BEGIN_NAMESPACE

class Q_QUICK3DJOLTPHYSICS_EXPORT WheelSettings : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVector3D position READ position WRITE setPosition NOTIFY positionChanged)
    Q_PROPERTY(QVector3D suspensionForcePoint READ suspensionForcePoint WRITE setSuspensionForcePoint NOTIFY suspensionForcePointChanged)
    Q_PROPERTY(QVector3D suspensionDirection READ suspensionDirection WRITE setSuspensionDirection NOTIFY suspensionDirectionChanged)
    Q_PROPERTY(QVector3D steeringAxis READ steeringAxis WRITE setSteeringAxis NOTIFY steeringAxisChanged)
    Q_PROPERTY(QVector3D wheelUp READ wheelUp WRITE setWheelUp NOTIFY wheelUpChanged)
    Q_PROPERTY(QVector3D wheelForward READ wheelForward WRITE setWheelForward NOTIFY wheelForwardChanged)
    Q_PROPERTY(float suspensionMinLength READ suspensionMinLength WRITE setSuspensionMinLength NOTIFY suspensionMinLengthChanged)
    Q_PROPERTY(float suspensionMaxLength READ suspensionMaxLength WRITE setSuspensionMaxLength NOTIFY suspensionMaxLengthChanged)
    Q_PROPERTY(float suspensionPreloadLength READ suspensionPreloadLength WRITE setSuspensionPreloadLength NOTIFY suspensionPreloadLengthChanged)
    Q_PROPERTY(SpringSettings *suspensionSpring READ suspensionSpring WRITE setSuspensionSpring NOTIFY suspensionSpringChanged)
    Q_PROPERTY(float radius READ radius WRITE setRadius NOTIFY radiusChanged)
    Q_PROPERTY(float width READ width WRITE setWidth NOTIFY widthChanged)
    Q_PROPERTY(bool enableSuspensionForcePoint READ enableSuspensionForcePoint WRITE setEnableSuspensionForcePoint NOTIFY enableSuspensionForcePointChanged)
    QML_NAMED_ELEMENT(WheelSettings)
    QML_UNCREATABLE("Use WheelSettingsWV")
public:
    explicit WheelSettings(QObject *parent = nullptr);
    ~WheelSettings() override;

    QVector3D position() const;
    void setPosition(const QVector3D &position);

    QVector3D suspensionForcePoint() const;
    void setSuspensionForcePoint(const QVector3D &suspensionForcePoint);

    QVector3D suspensionDirection() const;
    void setSuspensionDirection(const QVector3D &suspensionDirection);

    QVector3D steeringAxis() const;
    void setSteeringAxis(const QVector3D &steeringAxis);

    QVector3D wheelUp() const;
    void setWheelUp(const QVector3D &wheelUp);

    QVector3D wheelForward() const;
    void setWheelForward(const QVector3D &wheelForward);

    float suspensionMinLength() const;
    void setSuspensionMinLength(float suspensionMinLength);

    float suspensionMaxLength() const;
    void setSuspensionMaxLength(float suspensionMaxLength);

    float suspensionPreloadLength() const;
    void setSuspensionPreloadLength(float suspensionPreloadLength);

    SpringSettings *suspensionSpring() const;
    void setSuspensionSpring(SpringSettings *suspensionSpring);

    float radius() const;
    void setRadius(float radius);

    float width() const;
    void setWidth(float width);

    bool enableSuspensionForcePoint() const;
    void setEnableSuspensionForcePoint(bool enableSuspensionForcePoint);

signals:
    void positionChanged(const QVector3D &position);
    void suspensionForcePointChanged(const QVector3D &suspensionForcePoint);
    void suspensionDirectionChanged(const QVector3D &suspensionDirection);
    void steeringAxisChanged(const QVector3D &steeringAxis);
    void wheelUpChanged(const QVector3D &wheelUp);
    void wheelForwardChanged(const QVector3D &wheelForward);
    void suspensionMinLengthChanged(float suspensionMinLength);
    void suspensionMaxLengthChanged(float suspensionMaxLength);
    void suspensionPreloadLengthChanged(float suspensionPreloadLength);
    void suspensionSpringChanged(SpringSettings *suspensionSpring);
    void radiusChanged(float radius);
    void widthChanged(float width);
    void enableSuspensionForcePointChanged(bool enableSuspensionForcePoint);
    void changed();

protected:
    friend class VehicleConstraintSettings;

    virtual JPH::Ref<JPH::WheelSettings> createJoltWheelSettings() const;
    void applyToJoltWheelSettings(JPH::WheelSettings &settings) const;

private:
    QVector3D m_position;
    QVector3D m_suspensionForcePoint;
    QVector3D m_suspensionDirection = QVector3D(0, -1, 0);
    QVector3D m_steeringAxis = QVector3D(0, 1, 0);
    QVector3D m_wheelUp = QVector3D(0, 1, 0);
    QVector3D m_wheelForward = QVector3D(0, 0, 1);
    float m_suspensionMinLength = 0.3f;
    float m_suspensionMaxLength = 0.5f;
    float m_suspensionPreloadLength = 0.0f;
    SpringSettings *m_suspensionSpring = nullptr;
    float m_radius = 0.3f;
    float m_width = 0.1f;
    bool m_enableSuspensionForcePoint = false;
};

class Q_QUICK3DJOLTPHYSICS_EXPORT WheelSettingsWV : public WheelSettings
{
    Q_OBJECT
    Q_PROPERTY(float inertia READ inertia WRITE setInertia NOTIFY inertiaChanged)
    Q_PROPERTY(float angularDamping READ angularDamping WRITE setAngularDamping NOTIFY angularDampingChanged)
    Q_PROPERTY(float maxSteerAngle READ maxSteerAngle WRITE setMaxSteerAngle NOTIFY maxSteerAngleChanged)
    Q_PROPERTY(LinearCurve *longitudinalFriction READ longitudinalFriction WRITE setLongitudinalFriction NOTIFY longitudinalFrictionChanged)
    Q_PROPERTY(LinearCurve *lateralFriction READ lateralFriction WRITE setLateralFriction NOTIFY lateralFrictionChanged)
    Q_PROPERTY(float maxBrakeTorque READ maxBrakeTorque WRITE setMaxBrakeTorque NOTIFY maxBrakeTorqueChanged)
    Q_PROPERTY(float maxHandBrakeTorque READ maxHandBrakeTorque WRITE setMaxHandBrakeTorque NOTIFY maxHandBrakeTorqueChanged)
    QML_NAMED_ELEMENT(WheelSettingsWV)
public:
    explicit WheelSettingsWV(QObject *parent = nullptr);
    ~WheelSettingsWV() override;

    float inertia() const;
    void setInertia(float inertia);

    float angularDamping() const;
    void setAngularDamping(float angularDamping);

    float maxSteerAngle() const;
    void setMaxSteerAngle(float maxSteerAngle);

    LinearCurve *longitudinalFriction() const;
    void setLongitudinalFriction(LinearCurve *longitudinalFriction);

    LinearCurve *lateralFriction() const;
    void setLateralFriction(LinearCurve *lateralFriction);

    float maxBrakeTorque() const;
    void setMaxBrakeTorque(float maxBrakeTorque);

    float maxHandBrakeTorque() const;
    void setMaxHandBrakeTorque(float maxHandBrakeTorque);

signals:
    void inertiaChanged(float inertia);
    void angularDampingChanged(float angularDamping);
    void maxSteerAngleChanged(float maxSteerAngle);
    void longitudinalFrictionChanged(LinearCurve *longitudinalFriction);
    void lateralFrictionChanged(LinearCurve *lateralFriction);
    void maxBrakeTorqueChanged(float maxBrakeTorque);
    void maxHandBrakeTorqueChanged(float maxHandBrakeTorque);

protected:
    JPH::Ref<JPH::WheelSettings> createJoltWheelSettings() const override;

private:
    void connectCurve(LinearCurve *curve);

    float m_inertia = 0.9f;
    float m_angularDamping = 0.2f;
    float m_maxSteerAngle = 70.0f;
    LinearCurve *m_longitudinalFriction = nullptr;
    LinearCurve *m_lateralFriction = nullptr;
    float m_maxBrakeTorque = 1500.0f;
    float m_maxHandBrakeTorque = 4000.0f;
};

QT_END_NAMESPACE

#endif // WHEELSETTINGS_P_H
