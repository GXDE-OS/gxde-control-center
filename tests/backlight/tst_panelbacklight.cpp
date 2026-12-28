// SPDX-License-Identifier: GPL-3.0-or-later
#include "wayland/panelbacklight.h"

#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace GxdeScreen;

class TestPanelBacklight : public QObject
{
    Q_OBJECT
    QTemporaryDir root;
    QString path(const QString &file) const { return root.filePath("panel/" + file); }
    void put(const QString &file, int raw)
    {
        QFile f(path(file));
        QVERIFY(f.open(QIODevice::WriteOnly));
        const auto data = QByteArray::number(raw) + '\n';
        QCOMPARE(f.write(data), data.size());
    }
    int raw() const
    {
        QFile f(path("brightness"));
        if (!f.open(QIODevice::ReadOnly))
            return -1;
        return f.readAll().trimmed().toInt();
    }
    Output panel, external;

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(root.isValid());
        QVERIFY(QDir(root.path()).mkdir("panel"));
        panel.name = "eDP-1";
        external.name = "HDMI-A-1";
        external.brightness = 42;
    }
    void init()
    {
        put("max_brightness", 82311);
        put("brightness", 74080);
        put("actual_brightness", 74080);
    }
    void refreshAndFeedback()
    {
        PanelBacklight backend(root.path());
        QSignalSpy changes(&backend, &PanelBacklight::brightnessChanged);
        QList<Output> outputs{external, panel};
        backend.update(outputs);
        QCOMPARE(backend.output(), panel.name);
        QCOMPARE(outputs[0].brightness, 42);
        QCOMPARE(outputs[1].brightness, 90);
        QCOMPARE(raw(), 74080);
        changes.clear();
        put("brightness", 41156);
        // A query may arrive before the kernel's POLLPRI notification.
        for (int i = 0; i < 2; ++i) {
            outputs = {external, panel};
            backend.update(outputs);
        }
        QCOMPARE(changes.size(), 1);
        QCOMPARE(changes.first().at(0).toString(), panel.name);
        QCOMPARE(changes.first().at(1).toInt(), 50);
        QVERIFY(backend.setPercent(80, [] { return false; }));
        QCOMPARE(raw(), 65849);
        QCOMPARE(changes.size(), 2);
        QCOMPARE(changes.last().at(1).toInt(), 80);
    }
    void softwareMigration()
    {
        PanelBacklight backend(root.path());
        QList<Output> outputs{panel};
        outputs[0].brightness = 65;
        backend.update(outputs);
        QCOMPARE(raw(), 74080); // never write on discovery
        int resets = 0;
        QVERIFY(!backend.setPercent(75, [&] { ++resets; return false; }));
        QCOMPARE(raw(), 74080);
        QVERIFY(backend.setPercent(75, [&] { ++resets; return true; }));
        QCOMPARE(raw(), 61733);
        QVERIFY(backend.setPercent(95, [&] { ++resets; return true; }));
        QCOMPARE(resets, 2);
        QCOMPARE(raw(), 78195);
    }
    void ambiguousOrDisabled()
    {
        PanelBacklight backend(root.path());
        for (const QString &name : {QString("LVDS-1"), QString("DSI-1"), QString("eDP-1-2")}) {
            QList<Output> outputs{panel};
            outputs.first().name = name;
            backend.update(outputs);
            QCOMPARE(backend.output(), name);
            outputs.first().enabled = false;
            backend.update(outputs);
            QVERIFY(backend.output().isEmpty());
        }
        QList<Output> outputs{external};
        backend.update(outputs);
        QVERIFY(backend.output().isEmpty());
        outputs = {panel, panel};
        outputs.last().name = "eDP-2";
        backend.update(outputs);
        QVERIFY(backend.output().isEmpty());
        QTemporaryDir second(root.filePath("second-XXXXXX"));
        QVERIFY(second.isValid());
        outputs = {panel};
        backend.update(outputs);
        QVERIFY(backend.output().isEmpty());
        QVERIFY(!backend.setPercent(50, [] { return true; }));
        QCOMPARE(raw(), 74080);
    }
    void readOnlyDevice()
    {
        const auto file = path("brightness");
        const auto original = QFile::permissions(file);
        QVERIFY(QFile::setPermissions(file, QFileDevice::ReadOwner));
        const bool writable = QFileInfo(file).isWritable();
        PanelBacklight backend(root.path());
        QList<Output> outputs{panel};
        backend.update(outputs);
        QVERIFY(QFile::setPermissions(file, original));
        if (writable)
            QSKIP("This account can write read-only fixtures");
        QVERIFY(backend.output().isEmpty());
        QCOMPARE(outputs.first().brightness, panel.brightness);
        QCOMPARE(raw(), 74080);
        backend.update(outputs);
        QCOMPARE(backend.output(), panel.name);
    }
    void invalidAndCoarseLevels()
    {
        PanelBacklight backend(root.path());
        QList<Output> outputs{panel};
        put("max_brightness", 0);
        backend.update(outputs);
        QVERIFY(backend.output().isEmpty());
        put("max_brightness", 3);
        backend.update(outputs);
        QVERIFY(backend.output().isEmpty()); // brightness exceeds the maximum
        put("brightness", 2);
        backend.update(outputs);
        QCOMPARE(outputs[0].brightness, 67);
        QVERIFY(!backend.setPercent(-1, [] { return true; }));
        QVERIFY(!backend.setPercent(101, [] { return true; }));
        QCOMPARE(raw(), 2);
        QVERIFY(backend.setPercent(0, [] { return true; }));
        QCOMPARE(raw(), 1); // never switch off a panel by rounding down
    }
};

QTEST_GUILESS_MAIN(TestPanelBacklight)
#include "tst_panelbacklight.moc"
