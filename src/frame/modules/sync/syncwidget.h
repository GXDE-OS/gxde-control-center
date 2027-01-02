#ifndef SYNCWIDGET_H
#define SYNCWIDGET_H

#include "modules/modulewidget.h"
#include <QWidget>
#include <QPushButton>
#include <QVBoxLayout>

class QShowEvent;

namespace dcc {
namespace widgets {
class SettingsGroup;
class NextPageWidget;
}
namespace cloudsync {
class SyncModel;
class SyncWidget : public ModuleWidget {
    Q_OBJECT
public:
    explicit SyncWidget();
    void setModel(const SyncModel* const model);

protected:
    void showEvent(QShowEvent *event) override;

Q_SIGNALS:
    void requestLogin() const;
    void requestShowSyncDetails();

private:
    void onUserInfoChanged(const QVariantMap& userinfo);
    void updateSyncConfigButton();

private:
    QPushButton *m_accountBtn;
    QPushButton *m_syncConfigBtn;
    const SyncModel* m_model;
    widgets::SettingsGroup* m_userButtonGrp;
    widgets::NextPageWidget* m_userButton;
};
}  // namespace cloudsync
}  // namespace dcc

#endif  // SYNCWIDGET_H
