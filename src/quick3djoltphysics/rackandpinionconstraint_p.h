#ifndef RACKANDPINIONCONSTRAINT_P_H
#define RACKANDPINIONCONSTRAINT_P_H

#include "abstracttwobodyphysicsconstraint_p.h"
#include "hingeconstraint_p.h"
#include "sliderconstraint_p.h"

#include <QtQuick3DJoltPhysics/qtquick3djoltphysicsglobal.h>
#include <QtQuick3D/private/qquick3dnode_p.h>
#include <QtQml/QQmlEngine>

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Constraints/RackAndPinionConstraint.h>

#include <QVector3D>

QT_BEGIN_NAMESPACE

class Q_QUICK3DJOLTPHYSICS_EXPORT RackAndPinionConstraintSettings : public AbstractTwoBodyPhysicsConstraintSettings
{
    Q_OBJECT
    Q_PROPERTY(QVector3D hingeAxis READ hingeAxis WRITE setHingeAxis NOTIFY hingeAxisChanged)
    Q_PROPERTY(QVector3D sliderAxis READ sliderAxis WRITE setSliderAxis NOTIFY sliderAxisChanged)
    Q_PROPERTY(float ratio READ ratio WRITE setRatio NOTIFY ratioChanged)
    QML_NAMED_ELEMENT(RackAndPinionConstraintSettings)
public:
    explicit RackAndPinionConstraintSettings(QObject *parent = nullptr);

    QVector3D hingeAxis() const;
    void setHingeAxis(const QVector3D &hingeAxis);

    QVector3D sliderAxis() const;
    void setSliderAxis(const QVector3D &sliderAxis);

    float ratio() const;
    void setRatio(float ratio);

    JPH::Ref<JPH::TwoBodyConstraintSettings> createJoltTwoBodyConstraintSettings(const QQuick3DNode *localFrame = nullptr) const override;
    void mapToWorld(JPH::TwoBodyConstraintSettings *settings,
                    const QQuick3DNode *localFrame) const override;

signals:
    void hingeAxisChanged(const QVector3D &hingeAxis);
    void sliderAxisChanged(const QVector3D &sliderAxis);
    void ratioChanged(float ratio);

private:
    QVector3D m_hingeAxis = QVector3D(0, 0, 1);
    QVector3D m_sliderAxis = QVector3D(1, 0, 0);
    float m_ratio = 1.0f;
};

class Q_QUICK3DJOLTPHYSICS_EXPORT RackAndPinionConstraint : public AbstractTwoBodyPhysicsConstraint
{
    Q_OBJECT
    Q_PROPERTY(RackAndPinionConstraintSettings *settings READ settings WRITE setSettings NOTIFY settingsChanged)
    Q_PROPERTY(HingeConstraint *pinionConstraint READ pinionConstraint WRITE setPinionConstraint NOTIFY pinionConstraintChanged)
    Q_PROPERTY(SliderConstraint *rackConstraint READ rackConstraint WRITE setRackConstraint NOTIFY rackConstraintChanged)
    QML_NAMED_ELEMENT(RackAndPinionConstraint)
public:
    explicit RackAndPinionConstraint(QObject *parent = nullptr);
    ~RackAndPinionConstraint() override;

    RackAndPinionConstraintSettings *settings() const;
    void setSettings(RackAndPinionConstraintSettings *settings);

    HingeConstraint *pinionConstraint() const;
    void setPinionConstraint(HingeConstraint *constraint);

    SliderConstraint *rackConstraint() const;
    void setRackConstraint(SliderConstraint *constraint);

    Q_INVOKABLE float getTotalLambda() const;

    Q_INVOKABLE static float getRatioFromTeeth(int rackNumTeeth, float rackLength, int pinionNumTeeth);

signals:
    void settingsChanged(RackAndPinionConstraintSettings *settings);
    void pinionConstraintChanged(HingeConstraint *constraint);
    void rackConstraintChanged(SliderConstraint *constraint);

protected:
    void updateJoltObject() override;

private:
    void linkRackAndPinionConstraints();
    void watchPinionHinge(HingeConstraint *hinge, QMetaObject::Connection &body1Connection,
                          QMetaObject::Connection &body2Connection);
    void watchRackSlider(SliderConstraint *slider, QMetaObject::Connection &body1Connection,
                         QMetaObject::Connection &body2Connection);

    RackAndPinionConstraintSettings *m_settings = nullptr;
    HingeConstraint *m_pinionConstraint = nullptr;
    SliderConstraint *m_rackConstraint = nullptr;
    QMetaObject::Connection m_pinionBody1SignalConnection;
    QMetaObject::Connection m_pinionBody2SignalConnection;
    QMetaObject::Connection m_rackBody1SignalConnection;
    QMetaObject::Connection m_rackBody2SignalConnection;
};

QT_END_NAMESPACE

#endif // RACKANDPINIONCONSTRAINT_P_H
