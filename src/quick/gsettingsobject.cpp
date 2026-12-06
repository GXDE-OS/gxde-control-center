/*
 * Copyright (C) 2026 CharOfString <charofstring.cc>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "gsettingsobject.h"

#include <QGSettings>

namespace dcc {
namespace quick {

namespace {

// QGSettings uses camel case keys in changed() and get().
QString toCamel(const QString &key)
{
    QString out;
    bool upper = false;
    for (const QChar c : key) {
        if (c == '-') {
            upper = true;
            continue;
        }
        out.append(upper ? c.toUpper() : c);
        upper = false;
    }
    return out;
}

QString toDash(const QString &key)
{
    QString out;
    for (const QChar c : key) {
        if (c.isUpper()) {
            out.append('-');
            out.append(c.toLower());
        } else {
            out.append(c);
        }
    }
    return out;
}

} // namespace

GSettingsObject::GSettingsObject(QObject *parent)
    : QObject(parent)
    , m_complete(false)
    , m_revision(0)
    , m_settings(nullptr)
{
}

GSettingsObject::~GSettingsObject() = default;

QString GSettingsObject::schema() const
{
    return m_schema;
}

void GSettingsObject::setSchema(const QString &schema)
{
    if (m_schema == schema)
        return;

    m_schema = schema;
    Q_EMIT schemaChanged();
    create();
}

QString GSettingsObject::path() const
{
    return m_path;
}

void GSettingsObject::setPath(const QString &path)
{
    if (m_path == path)
        return;

    m_path = path;
    Q_EMIT pathChanged();
    create();
}

bool GSettingsObject::valid() const
{
    return m_settings;
}

int GSettingsObject::revision() const
{
    return m_revision;
}

QVariant GSettingsObject::value(const QString &key) const
{
    if (!m_settings || !m_settings->keys().contains(toCamel(key)))
        return QVariant();

    return m_settings->get(key);
}

void GSettingsObject::setValue(const QString &key, const QVariant &value)
{
    if (m_settings && m_settings->keys().contains(toCamel(key)))
        m_settings->set(key, value);
}

bool GSettingsObject::hasKey(const QString &key) const
{
    return m_settings && m_settings->keys().contains(toCamel(key));
}

void GSettingsObject::reset(const QString &key)
{
    if (hasKey(key))
        m_settings->reset(key);
}

void GSettingsObject::componentComplete()
{
    m_complete = true;
    create();
}

void GSettingsObject::create()
{
    if (!m_complete)
        return;

    const bool wasValid = valid();
    delete m_settings;
    m_settings = nullptr;

    const QByteArray id = m_schema.toUtf8();
    if (!id.isEmpty() && QGSettings::isSchemaInstalled(id)) {
        m_settings = new QGSettings(id, m_path.toUtf8(), this);
        connect(m_settings, &QGSettings::changed, this, [this](const QString &key) {
            ++m_revision;
            Q_EMIT changed(toDash(key));
        });
    }

    if (wasValid != valid())
        Q_EMIT validChanged();
    ++m_revision;
    Q_EMIT changed(QString());
}

} // namespace quick
} // namespace dcc
