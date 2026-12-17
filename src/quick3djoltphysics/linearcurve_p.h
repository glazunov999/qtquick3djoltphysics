#ifndef LINEARCURVE_P_H
#define LINEARCURVE_P_H

#include <QtQuick3DJoltPhysics/qtquick3djoltphysicsglobal.h>
#include <QtQml/QQmlEngine>

#include <Jolt/Jolt.h>
#include <Jolt/Core/LinearCurve.h>

#include <QList>
#include <QVector2D>

QT_BEGIN_NAMESPACE

class VehicleEngineSettings;
class WheelSettingsWV;

class Q_QUICK3DJOLTPHYSICS_EXPORT LinearCurve : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QList<QVector2D> points READ points WRITE setPoints NOTIFY pointsChanged)
    QML_NAMED_ELEMENT(LinearCurve)
public:
    explicit LinearCurve(QObject *parent = nullptr);

    QList<QVector2D> points() const;
    void setPoints(const QList<QVector2D> &points);

signals:
    void pointsChanged();
    void changed();

private:
    friend class VehicleEngineSettings;
    friend class WheelSettingsWV;

    JPH::LinearCurve toJoltCurve() const;
    void setFromJoltCurve(const JPH::LinearCurve &curve);

    QList<QVector2D> m_points;
};

QT_END_NAMESPACE

#endif // LINEARCURVE_P_H
