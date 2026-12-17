#include "abstractphysicsmaterial.h"

#include <QHash>
#include <Jolt/Jolt.h>
#include <Jolt/Core/Color.h>
#include <Jolt/Physics/Collision/PhysicsMaterialSimple.h>

QT_BEGIN_NAMESPACE

static QHash<const JPH::PhysicsMaterial *, AbstractPhysicsMaterial *> s_materials;

static JPH::Color toJoltColor(const QColor &color)
{
    return JPH::Color(uint8_t(color.red()), uint8_t(color.green()), uint8_t(color.blue()),
                      uint8_t(color.alpha()));
}

AbstractPhysicsMaterial::AbstractPhysicsMaterial(QObject *parent)
    : QObject(parent)
{
    updateJoltMaterial();
}

AbstractPhysicsMaterial::~AbstractPhysicsMaterial()
{
    if (m_joltMaterial != nullptr) {
        s_materials.remove(m_joltMaterial);
        m_joltMaterial->Release();
        m_joltMaterial = nullptr;
    }
}

QString AbstractPhysicsMaterial::debugName() const
{
    return m_debugName;
}

void AbstractPhysicsMaterial::setDebugName(const QString &debugName)
{
    if (m_debugName == debugName)
        return;

    m_debugName = debugName;
    updateJoltMaterial();
    emit debugNameChanged(m_debugName);
    emit changed();
}

QColor AbstractPhysicsMaterial::debugColor() const
{
    return m_debugColor;
}

void AbstractPhysicsMaterial::setDebugColor(const QColor &debugColor)
{
    if (m_debugColor == debugColor)
        return;

    m_debugColor = debugColor;
    updateJoltMaterial();
    emit debugColorChanged(m_debugColor);
    emit changed();
}

const JPH::PhysicsMaterial *AbstractPhysicsMaterial::getJoltMaterial() const
{
    return m_joltMaterial;
}

AbstractPhysicsMaterial *AbstractPhysicsMaterial::fromJolt(const JPH::PhysicsMaterial *material)
{
    return s_materials.value(material, nullptr);
}

void AbstractPhysicsMaterial::updateJoltMaterial()
{
    if (m_joltMaterial != nullptr) {
        s_materials.remove(m_joltMaterial);
        m_joltMaterial->Release();
        m_joltMaterial = nullptr;
    }

    m_joltMaterial = new JPH::PhysicsMaterialSimple(m_debugName.toStdString(), toJoltColor(m_debugColor));
    m_joltMaterial->AddRef();
    s_materials.insert(m_joltMaterial, this);
}

QT_END_NAMESPACE
