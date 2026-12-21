#include "modules/display/displaymodel.h"
#include "modules/display/rotatedialog.h"
#include <QPromise>
#include <QSignalSpy>
#include <QTest>

using namespace dcc::display;

class DisplayRotationTest : public QObject
{
    Q_OBJECT

    void setupMonitor(Monitor &monitor, QString name, quint16 rotation)
    {
        QVERIFY(QMetaObject::invokeMethod(&monitor, "setName", Q_ARG(QString, name)));
        QVERIFY(QMetaObject::invokeMethod(&monitor, "setW", Q_ARG(int, 1280)));
        QVERIFY(QMetaObject::invokeMethod(&monitor, "setH", Q_ARG(int, 720)));
        QVERIFY(QMetaObject::invokeMethod(&monitor, "setRotate", Q_ARG(quint16, rotation)));
    }

private Q_SLOTS:
    void overlay()
    {
        auto *target = QGuiApplication::screens().last();
        Monitor monitor;
        setupMonitor(monitor, target->name().isEmpty() ? QStringLiteral("panel") : target->name(), 2);
        QElapsedTimer elapsed;
        elapsed.start();
        RotateDialog dialog(&monitor);
        QVERIFY(elapsed.elapsed() < 1000);
        dialog.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dialog));
        QCOMPARE(dialog.screen(), target);
        QCOMPARE(dialog.size(), target->geometry().size());
        const QColor shade = dialog.grab().toImage().pixelColor(5, 5);
        QCOMPARE(shade.alpha(), 153);
        QCOMPARE(shade.red(), 0);
#ifdef HAS_LAYER_SHELL
        if (Wayland::isWaylandSession()) {
            using Layer = LayerShellQt::Window;
            auto *layer = Layer::get(dialog.windowHandle());
            QVERIFY(layer);
            QCOMPARE(layer->layer(), Layer::LayerOverlay);
            QCOMPARE(layer->exclusionZone(), -1);
            QCOMPARE(layer->keyboardInteractivity(), Layer::KeyboardInteractivityExclusive);
            QCOMPARE(layer->anchors(), Layer::Anchors(Layer::AnchorTop | Layer::AnchorBottom |
                                                       Layer::AnchorLeft | Layer::AnchorRight));
        }
#endif
    }

    void finish_data()
    {
        QTest::addColumn<QString>("action");
        for (const char *action : {"right", "escape", "timeout", "save"})
            QTest::newRow(action) << QString::fromLatin1(action);
    }

    void finish()
    {
        QFETCH(QString, action);
        Monitor monitor;
        setupMonitor(monitor, QStringLiteral("panel"), 4);
        RotateDialog dialog(&monitor);
        QSignalSpy rotations(&dialog, &RotateDialog::requestRotate);
        QSignalSpy finished(&dialog, &QDialog::finished);
        dialog.show();
        QTest::mouseClick(&dialog, Qt::LeftButton, {}, QPoint(5, 7));
        QCOMPARE(rotations.size(), 1);
        QCOMPARE(rotations.first().at(1).toUInt(), 8u);
        QElapsedTimer elapsed;
        elapsed.start();
        if (action == "right")
            QTest::mouseClick(&dialog, Qt::RightButton);
        else if (action == "escape")
            QTest::keyClick(&dialog, Qt::Key_Escape);
        else if (action == "save")
            QTest::keyClick(&dialog, Qt::Key_S, Qt::ControlModifier);
        else {
            QVERIFY(finished.wait(17000));
            QVERIFY(elapsed.elapsed() >= 14500);
        }
        QCOMPARE(finished.size(), 1);
        if (action == "save") {
            QCOMPARE(dialog.result(), int(QDialog::Accepted));
            QCOMPARE(rotations.size(), 1);
        } else {
            QCOMPARE(dialog.result(), int(QDialog::Rejected));
            QCOMPARE(rotations.size(), 2);
            QCOMPARE(rotations.last().at(0).value<Monitor *>(), &monitor);
            QCOMPARE(rotations.last().at(1).toUInt(), 4u);
        }
    }

    void delayedSnapshot_data()
    {
        QTest::addColumn<bool>("cancel");
        QTest::newRow("early save") << false;
        QTest::newRow("early cancel") << true;
    }

    void delayedSnapshot()
    {
        QFETCH(bool, cancel);
        Monitor monitor;
        setupMonitor(monitor, QStringLiteral("panel"), 1);
        QPromise<QList<GxdeScreen::Output>> snapshot;
        snapshot.start();
        RotateDialog dialog(&monitor);
        dialog.captureGxdeSnapshot(snapshot.future());
        QSignalSpy rotations(&dialog, &RotateDialog::requestRotate);
        QSignalSpy finished(&dialog, &QDialog::finished);
        dialog.show();
        QTest::mouseClick(&dialog, Qt::LeftButton);
        QTest::keyClick(&dialog, Qt::Key_S, Qt::ControlModifier);
        QVERIFY(finished.isEmpty());
        QVERIFY(rotations.isEmpty());
        if (cancel)
            QTest::keyClick(&dialog, Qt::Key_Escape);

        GxdeScreen::Output live;
        live.name = monitor.name();
        live.transform = 2;
        snapshot.addResult(QList<GxdeScreen::Output>{live});
        snapshot.finish();
        QCoreApplication::sendPostedEvents();
        QCOMPARE(finished.size(), 1);
        if (cancel) {
            QCOMPARE(dialog.result(), int(QDialog::Rejected));
            QVERIFY(rotations.isEmpty());
        } else {
            QCOMPARE(dialog.result(), int(QDialog::Accepted));
            QCOMPARE(rotations.size(), 1);
            QCOMPARE(rotations.first().at(1).toUInt(), 8u);
        }
    }

    void copyMode()
    {
        DisplayModel model;
        Monitor left, right;
        setupMonitor(left, QStringLiteral("left"), 1);
        setupMonitor(right, QStringLiteral("right"), 2);
        for (auto *monitor : {&left, &right})
            QVERIFY(QMetaObject::invokeMethod(&model, "monitorAdded", Q_ARG(Monitor *, monitor)));
        QVERIFY(QMetaObject::invokeMethod(&model, "setPrimary", Q_ARG(QString, QStringLiteral("right"))));
        QCOMPARE(model.primaryMonitor(), &right);
        QVERIFY(model.monitorsIsIntersect());
        QVERIFY(QMetaObject::invokeMethod(&left, "setX", Q_ARG(int, -100)));
        QVERIFY(!model.monitorsIsIntersect());
        QVERIFY(QMetaObject::invokeMethod(&left, "setX", Q_ARG(int, 0)));
        RotateDialog dialog(&model);
        QSignalSpy all(&dialog, &RotateDialog::requestRotateAll);
        QSignalSpy restore(&dialog, &RotateDialog::requestRotate);
        dialog.setModal(true);
        dialog.show();
        auto surfaces = dialog.findChildren<QWidget *>(Qt::FindDirectChildrenOnly);
        surfaces.prepend(&dialog);
        QCOMPARE(surfaces.size(), QGuiApplication::screens().size());
        QSet<QScreen *> covered;
        for (auto *surface : surfaces) {
            QVERIFY(QTest::qWaitForWindowExposed(surface));
            covered.insert(surface->screen());
            QCOMPARE(surface->size(), surface->screen()->geometry().size());
            QTest::mouseClick(surface, Qt::LeftButton);
        }
        QCOMPARE(covered.size(), surfaces.size());
        QCOMPARE(all.size(), surfaces.size());
        QCOMPARE(all.first().first().toUInt(), 4u);
        QTest::keyClick(surfaces.last(), Qt::Key_Escape);
        QCOMPARE(restore.size(), 2);
        QCOMPARE(restore.at(0).at(0).value<Monitor *>(), &left);
        QCOMPARE(restore.at(0).at(1).toUInt(), 1u);
        QCOMPARE(restore.at(1).at(0).value<Monitor *>(), &right);
        QCOMPARE(restore.at(1).at(1).toUInt(), 2u);
    }
};

QTEST_MAIN(DisplayRotationTest)
#include "tst_displayrotation.moc"
