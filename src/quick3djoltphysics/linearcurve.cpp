#include "linearcurve_p.h"

QT_BEGIN_NAMESPACE

LinearCurve::LinearCurve(QObject *parent)
    : QObject(parent)
{
}

QList<QVector2D> LinearCurve::points() const
{
    return m_points;
}

void LinearCurve::setPoints(const QList<QVector2D> &points)
{
    if (m_points == points)
        return;
    m_points = points;
    emit pointsChanged();
    emit changed();
}

JPH::LinearCurve LinearCurve::toJoltCurve() const
{
    JPH::LinearCurve curve;
    curve.Reserve(uint(m_points.size()));
    for (const QVector2D &point : m_points)
        curve.AddPoint(point.x(), point.y());
    return curve;
}

void LinearCurve::setFromJoltCurve(const JPH::LinearCurve &curve)
{
    QList<QVector2D> points;
    points.reserve(int(curve.mPoints.size()));
    for (const JPH::LinearCurve::Point &point : curve.mPoints)
        points.append(QVector2D(point.mX, point.mY));
    setPoints(points);
}

QT_END_NAMESPACE
