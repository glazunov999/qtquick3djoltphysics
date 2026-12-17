#ifndef FIXEDCONSTRAINT_P_H
#define FIXEDCONSTRAINT_P_H

#include "abstracttwobodyphysicsconstraint_p.h"

#include <QtQuick3DJoltPhysics/qtquick3djoltphysicsglobal.h>
#include <QtQuick3D/private/qquick3dnode_p.h>
#include <QtQml/QQmlEngine>

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Constraints/FixedConstraint.h>

#include <QVector3D>

QT_BEGIN_NAMESPACE

class Q_QUICK3DJOLTPHYSICS_EXPORT FixedConstraintSettings : public AbstractTwoBodyPhysicsConstraintSettings
{
    Q_OBJECT
    Q_PROPERTY(bool autoDetectPoint READ autoDetectPoint WRITE setAutoDetectPoint NOTIFY autoDetectPointChanged)
    Q_PROPERTY(QVector3D point1 READ point1 WRITE setPoint1 NOTIFY point1Changed)
    Q_PROPERTY(QVector3D point2 READ point2 WRITE setPoint2 NOTIFY point2Changed)
    Q_PROPERTY(QVector3D axisX1 READ axisX1 WRITE setAxisX1 NOTIFY axisX1Changed)
    Q_PROPERTY(QVector3D axisX2 READ axisX2 WRITE setAxisX2 NOTIFY axisX2Changed)
    Q_PROPERTY(QVector3D axisY1 READ axisY1 WRITE setAxisY1 NOTIFY axisY1Changed)
    Q_PROPERTY(QVector3D axisY2 READ axisY2 WRITE setAxisY2 NOTIFY axisY2Changed)
    QML_NAMED_ELEMENT(FixedConstraintSettings)
public:
    explicit FixedConstraintSettings(QObject *parent = nullptr);

    bool autoDetectPoint() const;
    void setAutoDetectPoint(bool autoDetectPoint);

    QVector3D point1() const;
    void setPoint1(const QVector3D &point1);

    QVector3D point2() const;
    void setPoint2(const QVector3D &point2);

    QVector3D axisX1() const;
    void setAxisX1(const QVector3D &axisX1);

    QVector3D axisX2() const;
    void setAxisX2(const QVector3D &axisX2);

    QVector3D axisY1() const;
    void setAxisY1(const QVector3D &axisY1);

    QVector3D axisY2() const;
    void setAxisY2(const QVector3D &axisY2);

    JPH::Ref<JPH::TwoBodyConstraintSettings> createJoltTwoBodyConstraintSettings(const QQuick3DNode *localFrame = nullptr) const override;
    void mapToWorld(JPH::TwoBodyConstraintSettings *settings,
                    const QQuick3DNode *localFrame) const override;

signals:
    void autoDetectPointChanged(bool autoDetectPoint);
    void point1Changed(const QVector3D &point1);
    void point2Changed(const QVector3D &point2);
    void axisX1Changed(const QVector3D &axisX1);
    void axisX2Changed(const QVector3D &axisX2);
    void axisY1Changed(const QVector3D &axisY1);
    void axisY2Changed(const QVector3D &axisY2);

private:
    bool m_autoDetectPoint = false;
    QVector3D m_point1;
    QVector3D m_point2;
    QVector3D m_axisX1 = QVector3D(1, 0, 0);
    QVector3D m_axisX2 = QVector3D(1, 0, 0);
    QVector3D m_axisY1 = QVector3D(0, 1, 0);
    QVector3D m_axisY2 = QVector3D(0, 1, 0);
};

class Q_QUICK3DJOLTPHYSICS_EXPORT FixedConstraint : public AbstractTwoBodyPhysicsConstraint
{
    Q_OBJECT
    Q_PROPERTY(FixedConstraintSettings *settings READ settings WRITE setSettings NOTIFY settingsChanged)
    QML_NAMED_ELEMENT(FixedConstraint)
public:
    explicit FixedConstraint(QObject *parent = nullptr);
    ~FixedConstraint() override;

    FixedConstraintSettings *settings() const;
    void setSettings(FixedConstraintSettings *settings);

signals:
    void settingsChanged(FixedConstraintSettings *settings);

protected:
    void updateJoltObject() override;

private:
    FixedConstraintSettings *m_settings = nullptr;
};

QT_END_NAMESPACE

#endif // FIXEDCONSTRAINT_P_H
