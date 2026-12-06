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

#ifndef QTSUPPORT_H
#define QTSUPPORT_H

#include <QLibraryInfo>
#include <QObject>
#include <QVersionNumber>
#include <QtQml/qqmlregistration.h>

namespace quick {

// What the Qt we run on has. GXDE OS 25 has Qt 6.8, newer systems more.
class Features : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // RectangularShadow of QtQuick.Effects came in Qt 6.9.
    Q_PROPERTY(bool rectangularShadow READ rectangularShadow CONSTANT)

public:
    using QObject::QObject;

    bool rectangularShadow() const
    {
        return QLibraryInfo::version() >= QVersionNumber(6, 9);
    }
};

} // namespace quick

#endif // QTSUPPORT_H
