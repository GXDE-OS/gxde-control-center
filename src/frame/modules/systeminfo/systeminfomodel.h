/*
 * Copyright (C) 2011 ~ 2018 Deepin Technology Co., Ltd.
 *
 * Author:     sbw <sbw@sbw.so>
 *             kirigaya <kirigaya@mkacg.com>
 *             Hualet <mr.asianwang@gmail.com>
 *
 * Maintainer: sbw <sbw@sbw.so>
 *             kirigaya <kirigaya@mkacg.com>
 *             Hualet <mr.asianwang@gmail.com>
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

#ifndef SYSTEMINFOMODEL_H
#define SYSTEMINFOMODEL_H

#include <QObject>
#include <QPixmap>
#include <QProcess>

namespace dcc{
namespace systeminfo{

class SystemInfoModel : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString distroid READ distroid NOTIFY distroidChanged)
    Q_PROPERTY(QString distrover READ distrover NOTIFY distroverChanged)
    Q_PROPERTY(QString version READ version NOTIFY versionChanged)
    Q_PROPERTY(QString type READ type NOTIFY typeChanged)
    Q_PROPERTY(QString processor READ processor NOTIFY processorChanged)
    Q_PROPERTY(QString memory READ memory NOTIFY memoryChanged)
    Q_PROPERTY(QString disk READ disk NOTIFY diskChanged)
    Q_PROPERTY(QString kernelVersion READ kernelVersion CONSTANT)
    Q_PROPERTY(QString xdgSessionType READ xdgSessionType CONSTANT)
#ifndef DCC_DISABLE_GRUB
    Q_PROPERTY(bool bootDelay READ bootDelay NOTIFY bootDelayChanged)
    Q_PROPERTY(bool themeEnabled READ themeEnabled NOTIFY themeEnabledChanged)
    Q_PROPERTY(bool themeDisabled READ themeDisabled NOTIFY themeDisabledChanged)
    Q_PROPERTY(bool updating READ updating NOTIFY updatingChanged)
    Q_PROPERTY(QStringList entryLists READ entryLists NOTIFY entryListsChanged)
    Q_PROPERTY(QString defaultEntry READ defaultEntry NOTIFY defaultEntryChanged)
    Q_PROPERTY(QString backgroundPath READ backgroundPath NOTIFY backgroundPathChanged)
#endif
public:
    explicit SystemInfoModel(QObject *parent = 0);

#ifndef DCC_DISABLE_GRUB
    void setEntryLists(const QStringList& list);
    QStringList entryLists() const { return m_entryLists;}
    QString defaultEntry() const { return m_defaultEntry;}
#endif

    QString distroid() const { return m_distroid;}
    QString distrover() const { return m_distrover;}
    QString version() const { return m_version;}
    QString type() const { return m_type;}
    QString processor() const { return m_processor;}
    QString memory() const { return m_memory;}
    QString disk() const { return m_disk;}
    QString kernelVersion() const {
        QProcess process;
        process.start("uname", QStringList() << "-r");
        process.waitForStarted();
        process.waitForFinished();
        QString value = process.readAllStandardOutput().replace("\n", "");
        process.close();
        return value;
    }
    QString xdgSessionType() const {
        return QProcessEnvironment::systemEnvironment().value("XDG_SESSION_TYPE");
    }

#ifndef DCC_DISABLE_GRUB
    bool bootDelay() const;
    bool themeEnabled() const { return m_themeEnabled; }
    bool themeDisabled() const { return m_themeDisabled; }
    bool updating() const { return m_updating; }
    QPixmap background() const;
    void setBackground(const QPixmap &background);
    // File of the grub background, for QML.
    QString backgroundPath() const { return m_backgroundPath; }
    void setBackgroundPath(const QString &path);
#endif

Q_SIGNALS:
#ifndef DCC_DISABLE_GRUB
    void bootDelayChanged(const int timeout) const;
    void themeEnabledChanged(const bool enabled) const;
    void themeDisabledChanged(const bool disabled) const;
    void entryListsChanged(const QStringList &list);
    void defaultEntryChanged(const QString& entry);
    void updatingChanged(const bool &updating);
    void backgroundChanged(const QPixmap &pixmap);
    void backgroundPathChanged(const QString &path);
#endif
    void distroidChanged(const QString& distroid);
    void distroverChanged(const QString& distrover);
    void versionChanged(const QString& version);
    void typeChanged(const QString& type);
    void processorChanged(const QString& processor);
    void memoryChanged(const QString& memory);
    void diskChanged(const QString& disk);

public Q_SLOTS:
#ifndef DCC_DISABLE_GRUB
    void setBootDelay(bool bootDelay);
    void setThemeEnabled(const bool enabled);
    void setThemeDisabled(const bool disabled);
    void setDefaultEntry(const QString& entry);
    void setUpdating(bool updating);
#endif
    void setDistroID(const QString& distroid);
    void setDistroVer(const QString& distrover);
    void setVersion(const QString& version);
    void setType(qlonglong type);
    void setProcessor(const QString& processor);
    void setMemory(qulonglong memory);
    void setDisk(qulonglong disk);

private:
#ifndef DCC_DISABLE_GRUB
    bool m_bootDelay;
    bool m_themeEnabled;
    bool m_themeDisabled;
    bool m_updating;
    QStringList m_entryLists;
    QString m_defaultEntry;
    QPixmap m_background;
    QString m_backgroundPath;
#endif

    QString m_distroid;
    QString m_distrover;
    QString m_version;
    QString m_type;
    QString m_processor;
    QString m_memory;
    QString m_disk;
    QString m_kernelVersion;
};

}
}
#endif // SYSTEMINFOMODEL_H
