#ifndef RAYCASTRESULT_P_H
#define RAYCASTRESULT_P_H

#include <QtQuick3DJoltPhysics/qtquick3djoltphysicsglobal.h>

#include <QVector3D>

#include "abstractphysicsbody_p.h"
#include "abstractphysicsmaterial.h"
#include "softbody_p.h"

QT_BEGIN_NAMESPACE

class Q_QUICK3DJOLTPHYSICS_EXPORT RayCastResult
{
    Q_GADGET
    Q_PROPERTY(AbstractPhysicsBody *body READ body CONSTANT)
    Q_PROPERTY(SoftBody *softBody READ softBody CONSTANT)
    Q_PROPERTY(QVector3D position READ position CONSTANT)
    Q_PROPERTY(QVector3D normal READ normal CONSTANT)
    Q_PROPERTY(float fraction READ fraction CONSTANT)
    Q_PROPERTY(quint32 subShapeID2 READ subShapeID2 CONSTANT)
    Q_PROPERTY(AbstractPhysicsMaterial *material READ material CONSTANT)
public:
    RayCastResult();
    RayCastResult(AbstractPhysicsBody *body, SoftBody *softBody, const QVector3D &position, const QVector3D &normal, float fraction, quint32 subShapeID2, AbstractPhysicsMaterial *material = nullptr);

    AbstractPhysicsBody *body() const;
    SoftBody *softBody() const;
    QVector3D position() const;
    QVector3D normal() const;
    float fraction() const;
    quint32 subShapeID2() const;
    AbstractPhysicsMaterial *material() const;

private:
    AbstractPhysicsBody *m_body = nullptr;
    SoftBody *m_softBody = nullptr;
    QVector3D m_position;
    QVector3D m_normal;
    float m_fraction = 1.0f;
    quint32 m_subShapeID2 = ~quint32(0);
    AbstractPhysicsMaterial *m_material = nullptr;
};

Q_DECLARE_METATYPE(RayCastResult)

QT_END_NAMESPACE

#endif // RAYCASTRESULT_P_H
