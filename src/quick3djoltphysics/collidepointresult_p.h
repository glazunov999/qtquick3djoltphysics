#ifndef COLLIDEPOINTRESULT_P_H
#define COLLIDEPOINTRESULT_P_H

#include <QtQuick3DJoltPhysics/qtquick3djoltphysicsglobal.h>
#include <QtGlobal>

#include "abstractphysicsbody_p.h"
#include "abstractphysicsmaterial.h"
#include "softbody_p.h"

QT_BEGIN_NAMESPACE

class Q_QUICK3DJOLTPHYSICS_EXPORT CollidePointResult
{
    Q_GADGET
    Q_PROPERTY(AbstractPhysicsBody *body READ body CONSTANT)
    Q_PROPERTY(SoftBody *softBody READ softBody CONSTANT)
    Q_PROPERTY(quint32 subShapeID2 READ subShapeID2 CONSTANT)
    Q_PROPERTY(AbstractPhysicsMaterial *material READ material CONSTANT)
public:
    CollidePointResult();
    CollidePointResult(AbstractPhysicsBody *body, SoftBody *softBody, quint32 subShapeID2, AbstractPhysicsMaterial *material = nullptr);

    AbstractPhysicsBody *body() const;
    SoftBody *softBody() const;
    quint32 subShapeID2() const;
    AbstractPhysicsMaterial *material() const;

private:
    AbstractPhysicsBody *m_body = nullptr;
    SoftBody *m_softBody = nullptr;
    quint32 m_subShapeID2 = ~quint32(0);
    AbstractPhysicsMaterial *m_material = nullptr;
};

Q_DECLARE_METATYPE(CollidePointResult)

QT_END_NAMESPACE

#endif // COLLIDEPOINTRESULT_P_H
