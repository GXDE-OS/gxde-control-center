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

#ifndef GSETTINGSOBJECT_H
#define GSETTINGSOBJECT_H

#include <QObject>
#include <QVariant>
#include <QtQml/qqmlparserstatus.h>
#include <QtQml/qqmlregistration.h>

class QGSettings;

namespace dcc {
namespace quick {

// QGSettings for QML pages. Keys use the gsettings names, like
// "output-volume-max". Missing schemas give empty values.
class GSettingsObject : public QObject, public QQmlParserStatus
{
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)
    QML_NAMED_ELEMENT(GSettings)

    Q_PROPERTY(QString schema READ schema WRITE setSchema NOTIFY schemaChanged)
    Q_PROPERTY(QString path READ path WRITE setPath NOTIFY pathChanged)
    Q_PROPERTY(bool valid READ valid NOTIFY validChanged)
    // Goes up on each change. Use it in a binding to read value() again.
    Q_PROPERTY(int revision READ revision NOTIFY changed)

public:
    explicit GSettingsObject(QObject *parent = nullptr);
    ~GSettingsObject() override;

    QString schema() const;
    void setSchema(const QString &schema);
    QString path() const;
    void setPath(const QString &path);
    bool valid() const;
    int revision() const;

    Q_INVOKABLE QVariant value(const QString &key) const;
    Q_INVOKABLE void setValue(const QString &key, const QVariant &value);
    Q_INVOKABLE bool hasKey(const QString &key) const;
    Q_INVOKABLE void reset(const QString &key);

    void classBegin() override {}
    void componentComplete() override;

Q_SIGNALS:
    void schemaChanged();
    void pathChanged();
    void validChanged();
    // A key changed, with its gsettings name.
    void changed(const QString &key);

private:
    void create();

    QString m_schema;
    QString m_path;
    bool m_complete;
    int m_revision;
    QGSettings *m_settings;
};

} // namespace quick
} // namespace dcc

#endif // GSETTINGSOBJECT_H
