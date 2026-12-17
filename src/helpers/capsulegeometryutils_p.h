#ifndef CAPSULEGEOMETRYUTILS_P_H
#define CAPSULEGEOMETRYUTILS_P_H

#include <QVector3D>

QT_BEGIN_NAMESPACE

namespace CapsuleGeometryUtils {

inline QVector3D rotatedZ90(const QVector3D &vector)
{
    return QVector3D(vector.y(), -vector.x(), vector.z());
}

} // namespace CapsuleGeometryUtils

QT_END_NAMESPACE

#endif // CAPSULEGEOMETRYUTILS_P_H
