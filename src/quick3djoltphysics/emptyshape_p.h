#ifndef EMPTYSHAPE_P_H
#define EMPTYSHAPE_P_H

#include "abstractshape_p.h"

QT_BEGIN_NAMESPACE

class Q_QUICK3DJOLTPHYSICS_EXPORT EmptyShape : public AbstractShape
{
    Q_OBJECT
    QML_NAMED_ELEMENT(EmptyShape)
public:
    EmptyShape(QQuick3DNode *parent = nullptr);
    ~EmptyShape() override;

protected:
    void createJoltShape() override;
};

QT_END_NAMESPACE

#endif // EMPTYSHAPE_P_H
