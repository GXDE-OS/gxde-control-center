#include "syncwidget.h"
#include "syncmodel.h"
#include "widgets/settingsgroup.h"
#include "widgets/nextpagewidget.h"
#include "widgets/labels/tipslabel.h"
#include <QDebug>
#include <QProcess>
#include <QShowEvent>
#include <QStandardPaths>
#include <QToolTip>

using namespace dcc;
using namespace dcc::cloudsync;
using namespace dcc::widgets;

SyncWidget::SyncWidget()
    : ModuleWidget()
    , m_accountBtn(new QPushButton(tr("Login")))
    , m_syncConfigBtn(new QPushButton(tr("Manage Sync Configs")))
    , m_userButton(new NextPageWidget)
{
    setObjectName("CloudSync");
    setTitle(tr("Cloud Sync"));

    TipsLabel* tipsLabel = new TipsLabel;
    tipsLabel->setText(tr("Only supported in Mainland China at present"));
    tipsLabel->setWordWrap(true);
    tipsLabel->setContentsMargins(20, 0, 0, 0);

    m_centralLayout->setContentsMargins(0, 0, 0, 0);
    m_centralLayout->setSpacing(0);

    m_userButtonGrp = new SettingsGroup;
    m_userButtonGrp->appendItem(m_userButton);

    m_syncConfigBtn->setObjectName("syncConfigButton");
    updateSyncConfigButton();

    m_centralLayout->addWidget(m_userButtonGrp);
    m_centralLayout->addWidget(m_syncConfigBtn);
    m_centralLayout->addWidget(m_accountBtn);

    m_centralLayout->addWidget(tipsLabel);

    m_userButtonGrp->hide();
    m_userButton->hide();

    connect(m_accountBtn, &QPushButton::clicked, this, &SyncWidget::requestLogin);
    connect(m_userButton, &NextPageWidget::clicked, this, &SyncWidget::requestShowSyncDetails);
    connect(m_syncConfigBtn, &QPushButton::clicked, this, [this] {
        updateSyncConfigButton();
        if (!m_syncConfigBtn->isEnabled()) {
            return;
        }
        const QString executable = QStandardPaths::findExecutable("spark-pass-sync-client");
        if (executable.isEmpty()) {
            updateSyncConfigButton();
            return;
        }
        if (!QProcess::startDetached(executable, {})) {
            QToolTip::showText(
                m_syncConfigBtn->mapToGlobal(QPoint(0, m_syncConfigBtn->height())),
                tr("Failed to launch spark-pass-sync-client"),
                m_syncConfigBtn);
        }
    });
}

void SyncWidget::showEvent(QShowEvent *event)
{
    updateSyncConfigButton();
    ModuleWidget::showEvent(event);
}

void SyncWidget::updateSyncConfigButton()
{
    const bool available =
        !QStandardPaths::findExecutable("spark-pass-sync-client").isEmpty();
    m_syncConfigBtn->setEnabled(available);
    m_syncConfigBtn->setToolTip(
        available ? tr("Open the sync configuration manager")
                  : tr("spark-pass-sync-client is not installed"));
}

void SyncWidget::setModel(const SyncModel * const model)
{
    m_model = model;

    connect(model, &SyncModel::userInfoChanged, this, &SyncWidget::onUserInfoChanged);

    onUserInfoChanged(model->userinfo());
}

void SyncWidget::onUserInfoChanged(const QVariantMap &userinfo)
{
    const QString& username = userinfo["Username"].toString();
    const bool isLogind = !username.isEmpty();

    m_accountBtn->setVisible(!isLogind);
    m_userButton->setVisible(isLogind);
    m_userButtonGrp->setVisible(isLogind);

    if (isLogind) {
        m_userButton->setTitle(username);
    }
}
