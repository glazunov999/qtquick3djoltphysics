#ifndef PHYSICSMATERIALSIMPLE_P_H
#define PHYSICSMATERIALSIMPLE_P_H

#include "abstractphysicsmaterial.h"

QT_BEGIN_NAMESPACE

class Q_QUICK3DJOLTPHYSICS_EXPORT PhysicsMaterialSimple : public AbstractPhysicsMaterial
{
    Q_OBJECT
    QML_NAMED_ELEMENT(PhysicsMaterialSimple)
public:
    explicit PhysicsMaterialSimple(QObject *parent = nullptr);
};

QT_END_NAMESPACE

#endif // PHYSICSMATERIALSIMPLE_P_H
