#ifndef VNCREMOTE_H
#define VNCREMOTE_H

#include "widgets/contentwidget.h"
#include "widgets/translucentframe.h"
#include "widgets/nextpagewidget.h"
#include "widgets/titledslideritem.h"
#include "widgets/switchwidget.h"

#include <QObject>
#include <QVBoxLayout>
#include <QDebug>
#include <QPushButton>
#include <QDBusMessage>
#include "widgets/passwdeditwidget.h"

namespace dcc
{
class ContentWidget;
namespace display
{
class DisplayModel;

// VNC control, used by VNCRemote and the QML page.
// x11vnc is used on X11 sessions, wayvnc on Wayland sessions.
namespace vnc {
bool available();
QString backendName();
QString userName();
bool prepareWayvncCredentials(const QString &password);
bool enabled();
void setEnabled(bool enabled);
bool setPassword(const QString &password, const QString &repeat);
void removePassword();
void restart();
}

class VNCRemote : public ContentWidget
{
    Q_OBJECT
public:
    explicit VNCRemote(QWidget *parent = nullptr);

public Q_SLOTS:
    void setModel(DisplayModel *const model);


private:
    QVBoxLayout        *m_mainlayout;
    widgets::TranslucentFrame   *m_widget;
    dcc::widgets::SwitchWidget *m_enableSwitch;
    dcc::widgets::PasswdEditWidget *passwordFirst;
    dcc::widgets::PasswdEditWidget  *passwordAgain;
    dcc::widgets::TipsLabel *passwordTips;
    dcc::widgets::TipsLabel *passwordSettingStatus;
    QPushButton *setPasswordButton;
    QPushButton *removePasswordButton;



    void EnableOptionChange();
    void LoadSetting();
    void SetVNCPassword();
    void SetVNCEnabled();
    void RestartVNC();
    void RemovePassword();


};
}
}

#endif // VNCREMOTE_H
