// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "gxdescreen.h"

#include <QFile>
#include <QObject>
#include <functional>

class QSocketNotifier;

namespace GxdeScreen {

// One hardware channel shared by the quick panel and the per-output page.
// The compositor remains authoritative for all other outputs.
class PanelBacklight : public QObject
{
    Q_OBJECT
public:
    explicit PanelBacklight(const QString &root, QObject *parent = nullptr);
    static PanelBacklight *instance();
    static bool isInternal(const QString &name);
    void update(QList<Output> &outputs);
    QString output() const { return m_output; }
    bool setPercent(int percent, const std::function<bool()> &resetSoftware);

Q_SIGNALS:
    void brightnessChanged(const QString &name, int percent);

private:
    void watch(const QString &device);
    void refresh();
    void publish(int raw);
    QString m_root;
    QString m_device;
    QString m_output;
    QFile m_events;
    QSocketNotifier *m_notifier = nullptr;
    int m_maximum = 0;
    int m_percent = -1;
    int m_software = 100;
};

} // namespace GxdeScreen
