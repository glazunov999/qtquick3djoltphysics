#ifndef COLLIDESHAPERESULT_P_H
#define COLLIDESHAPERESULT_P_H

#include <QtQuick3DJoltPhysics/qtquick3djoltphysicsglobal.h>

#include <QVector3D>

#include "abstractphysicsbody_p.h"
#include "abstractphysicsmaterial.h"
#include "softbody_p.h"

QT_BEGIN_NAMESPACE

class Q_QUICK3DJOLTPHYSICS_EXPORT CollideShapeResult
{
    Q_GADGET
    Q_PROPERTY(QVector3D contactPointOn1 READ contactPointOn1 CONSTANT)
    Q_PROPERTY(QVector3D contactPointOn2 READ contactPointOn2 CONSTANT)
    Q_PROPERTY(QVector3D penetrationAxis READ penetrationAxis CONSTANT)
    Q_PROPERTY(float penetrationDepth READ penetrationDepth CONSTANT)
    Q_PROPERTY(QVector3D surfaceNormal READ surfaceNormal CONSTANT)
    Q_PROPERTY(AbstractPhysicsBody *body2 READ body2 CONSTANT)
    Q_PROPERTY(SoftBody *softBody2 READ softBody2 CONSTANT)
    Q_PROPERTY(quint32 subShapeID1 READ subShapeID1 CONSTANT)
    Q_PROPERTY(quint32 subShapeID2 READ subShapeID2 CONSTANT)
    Q_PROPERTY(AbstractPhysicsMaterial *material READ material CONSTANT)
public:
    CollideShapeResult();
    CollideShapeResult(const QVector3D &contactPointOn1,
                       const QVector3D &contactPointOn2,
                       const QVector3D &penetrationAxis,
                       float penetrationDepth,
                       const QVector3D &surfaceNormal,
                       AbstractPhysicsBody *body2,
                       SoftBody *softBody2,
                       quint32 subShapeID1,
                       quint32 subShapeID2,
                       AbstractPhysicsMaterial *material = nullptr);

    QVector3D contactPointOn1() const;
    QVector3D contactPointOn2() const;
    QVector3D penetrationAxis() const;
    float penetrationDepth() const;
    QVector3D surfaceNormal() const;
    AbstractPhysicsBody *body2() const;
    SoftBody *softBody2() const;
    quint32 subShapeID1() const;
    quint32 subShapeID2() const;
    AbstractPhysicsMaterial *material() const;

private:
    QVector3D m_contactPointOn1;
    QVector3D m_contactPointOn2;
    QVector3D m_penetrationAxis;
    float m_penetrationDepth = 0.0f;
    QVector3D m_surfaceNormal;
    AbstractPhysicsBody *m_body2 = nullptr;
    SoftBody *m_softBody2 = nullptr;
    quint32 m_subShapeID1 = ~quint32(0);
    quint32 m_subShapeID2 = ~quint32(0);
    AbstractPhysicsMaterial *m_material = nullptr;
};

QT_END_NAMESPACE

#endif // COLLIDESHAPERESULT_P_H
