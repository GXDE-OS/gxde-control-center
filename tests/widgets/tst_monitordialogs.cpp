#include "modules/display/displaymodel.h"
#include "modules/display/monitorsettingdialog.h"
#include <QPushButton>
#include <QSignalSpy>
#include <QTest>

using namespace dcc::display;

class MonitorDialogsTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void closeAll_data()
    {
        QTest::addColumn<QString>("action");
        QTest::addColumn<int>("result");
        QTest::addColumn<bool>("onPrimary");
        for (bool onPrimary : {false, true}) {
            const QByteArray screen = onPrimary ? "primary " : "other ";
            QTest::newRow(screen + "cancel") << "Cancel" << int(QDialog::Rejected) << onPrimary;
            QTest::newRow(screen + "save") << "Save" << int(QDialog::Accepted) << onPrimary;
            QTest::newRow(screen + "escape") << "" << int(QDialog::Rejected) << onPrimary;
        }
    }

    // Any one dialog closes the dialogs on all screens, with its result.
    void closeAll()
    {
        QFETCH(QString, action);
        QFETCH(int, result);
        QFETCH(bool, onPrimary);

        Monitor left, right;
        DisplayModel model;
        int x = 0;
        for (Monitor *monitor : {&left, &right}) {
            QVERIFY(QMetaObject::invokeMethod(monitor, "setName", Q_ARG(QString, QString("panel%1").arg(x))));
            QVERIFY(QMetaObject::invokeMethod(monitor, "setX", Q_ARG(int, x)));
            QVERIFY(QMetaObject::invokeMethod(monitor, "setW", Q_ARG(int, 1280)));
            QVERIFY(QMetaObject::invokeMethod(monitor, "setH", Q_ARG(int, 720)));
            QVERIFY(QMetaObject::invokeMethod(&model, "monitorAdded", Q_ARG(Monitor *, monitor)));
            x += 1280;
        }

        MonitorSettingDialog dialog(&model);
        QSignalSpy finished(&dialog, &QDialog::finished);
        QSignalSpy saved(&dialog, &MonitorSettingDialog::requestApplySave);
        dialog.show();
        const auto others = dialog.findChildren<MonitorSettingDialog *>();
        QCOMPARE(others.size(), 1);
        QVERIFY(others.first()->isVisible());

        MonitorSettingDialog *target = onPrimary ? &dialog : others.first();
        if (action.isEmpty()) {
            QTest::keyClick(target, Qt::Key_Escape);
        } else {
            QPushButton *button = nullptr;
            for (QPushButton *candidate : target->findChildren<QPushButton *>()) {
                if (candidate->text() == action && candidate->window() == target)
                    button = candidate;
            }
            QVERIFY(button);
            QTest::mouseClick(button, Qt::LeftButton);
        }
        QCOMPARE(finished.size(), 1);
        QCOMPARE(dialog.result(), result);
        QCOMPARE(saved.size(), action == "Save" ? 1 : 0);
        QVERIFY(!dialog.isVisible());
    }
};

QTEST_MAIN(MonitorDialogsTest)
#include "tst_monitordialogs.moc"
