#include "widgets/labels/normallabel.h"
#include "widgets/nextpagewidget.h"
#include "widgets/settingsgroup.h"

#include <QApplication>
#include <QFile>
#include <QLabel>
#include <QScrollArea>
#include <QScrollBar>
#include <QTextLayout>
#include <QVBoxLayout>
#include <QtTest>

using namespace dcc::widgets;

namespace {
const QString longSsid = QStringLiteral("GXDE-Guest-Wireless-Network-5GHz");

struct NetworkRows
{
    QWidget window;
    SettingsGroup *group = new SettingsGroup;
    NextPageWidget *shortRow = new NextPageWidget;
    NextPageWidget *longRow = new NextPageWidget;
    NextPageWidget *followingRow = new NextPageWidget;

    NetworkRows(int width)
    {
        shortRow->setTitle(QStringLiteral("WiFi"));
        longRow->setTitle(longSsid);
        followingRow->setTitle(QStringLiteral("Following setting"));
        group->appendItem(shortRow);
        group->appendItem(longRow);
        group->appendItem(followingRow);

        auto *layout = new QVBoxLayout(&window);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(0);
        layout->addWidget(group);
        layout->addStretch();
        auto palette = window.palette();
        palette.setColor(QPalette::Window, QColor("#303844"));
        palette.setColor(QPalette::WindowText, Qt::white);
        window.setPalette(palette);
        window.setAutoFillBackground(true);
        window.resize(width, 400);
        window.setFixedWidth(width);
        window.show();
    }
};
}

class SettingItemsTest : public QObject
{
    Q_OBJECT

    void checkTitle(NextPageWidget *row)
    {
        auto *title = row->findChild<NormalLabel *>();
        QVERIFY(title);
        QVERIFY(title->wordWrap());
        QTextLayout text(QString(title->text()).replace(QLatin1Char('\n'), QChar::LineSeparator), title->font());
        QTextOption option;
        option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
        text.setTextOption(option);
        text.beginLayout();
        qreal height = 0;
        for (QTextLine line = text.createLine(); line.isValid(); line = text.createLine()) {
            line.setLineWidth(title->width());
            QVERIFY2(line.naturalTextWidth() <= title->width(), "SSID text overflows horizontally");
            height += line.height();
        }
        text.endLayout();
        // SettingsGroup coalesces layout requests through its existing timer.
        QTRY_VERIFY_WITH_TIMEOUT(height <= title->height(), 500);
        const QRect labelRect(title->mapTo(row, QPoint()), title->size());
        QVERIFY(row->rect().contains(labelRect));
        QVERIFY(labelRect.top() >= 8);
        QVERIFY(labelRect.bottom() < row->height() - 8);
    }

private Q_SLOTS:
    void initTestCase()
    {
        QFont font = qApp->font();
        font.setPixelSize(15);
        qApp->setFont(font);
        QString style;
        for (const char *path : {":/widgets/themes/common/common.qss", ":/widgets/themes/dark/dark.qss"}) {
            QFile file(QString::fromLatin1(path));
            QVERIFY(file.open(QIODevice::ReadOnly));
            style += QString::fromUtf8(file.readAll());
        }
        qApp->setStyleSheet(style);
        QVERIFY(longSsid.toUtf8().size() <= 32);
    }

    void rows_data()
    {
        QTest::addColumn<int>("width");
        QTest::newRow("narrow") << 220;
        QTest::newRow("wide") << 420;
    }

    void rows()
    {
        QFETCH(int, width);
        NetworkRows rows(width);
        QVERIFY(QTest::qWaitForWindowExposed(&rows.window));
        QTRY_COMPARE_WITH_TIMEOUT(rows.group->height(),
            rows.shortRow->height() + rows.longRow->height() + rows.followingRow->height() + 2, 500);

        const QString prefix = qEnvironmentVariable("DCC_SCREENSHOT_PREFIX");
        if (!prefix.isEmpty())
            QVERIFY(rows.window.grab().save(prefix + QStringLiteral("-widgets-%1.png").arg(width)));

        QCOMPARE(rows.window.width(), width);
        QCOMPARE(rows.shortRow->height(), 36);
        QCOMPARE(rows.followingRow->height(), 36);
        if (width == 220)
            QVERIFY(rows.longRow->height() > 36);
        else
            QCOMPARE(rows.longRow->height(), 36);
        checkTitle(rows.shortRow);
        checkTitle(rows.longRow);
        checkTitle(rows.followingRow);
        QVERIFY(rows.followingRow->y() >= rows.longRow->geometry().bottom() + 1);
    }

    void resizeAndTranslate()
    {
        NetworkRows rows(420);
        QVERIFY(QTest::qWaitForWindowExposed(&rows.window));
        QTRY_COMPARE_WITH_TIMEOUT(rows.group->height(), 110, 500);
        rows.window.setFixedWidth(220);
        QTRY_VERIFY_WITH_TIMEOUT(rows.longRow->height() > 36, 500);
        checkTitle(rows.longRow);
        QTRY_COMPARE_WITH_TIMEOUT(rows.group->height(), rows.longRow->height() + 74, 500);
        rows.longRow->setTitle(QStringLiteral("GXDEGuestWirelessNetworkOffice5G"));
        QTRY_VERIFY_WITH_TIMEOUT(rows.longRow->height() > 36, 500);
        checkTitle(rows.longRow);

        rows.window.setFixedWidth(420);
        QTRY_COMPARE_WITH_TIMEOUT(rows.longRow->height(), 36, 500);
        QTRY_COMPARE_WITH_TIMEOUT(rows.group->height(), 110, 500);
        rows.longRow->setTitle(QStringLiteral("Automatically connect to this wireless network when it is available and remember the selected connection settings"));
        QTRY_VERIFY_WITH_TIMEOUT(rows.longRow->height() > 36, 500);
        checkTitle(rows.longRow);
        QTRY_COMPARE_WITH_TIMEOUT(rows.group->height(), rows.longRow->height() + 74, 500);
        rows.longRow->setTitle(QStringLiteral("WiFi"));
        QTRY_COMPARE_WITH_TIMEOUT(rows.longRow->height(), 36, 500);
        QTRY_COMPARE_WITH_TIMEOUT(rows.group->height(), 110, 500);
    }

    void fontAndLineBreaks()
    {
        NetworkRows rows(420);
        QVERIFY(QTest::qWaitForWindowExposed(&rows.window));
        auto *title = rows.longRow->findChild<NormalLabel *>();
        QVERIFY(title);
        rows.longRow->setTitle(QStringLiteral("First line\nSecond line"));
        QTRY_VERIFY_WITH_TIMEOUT(rows.longRow->height() >= 2 * title->fontMetrics().height() + 16, 500);
        checkTitle(rows.longRow);

        rows.longRow->setTitle(longSsid);
        QFont font = title->font();
        font.setPixelSize(26);
        title->setFont(font);
        QTRY_VERIFY_WITH_TIMEOUT(rows.longRow->height() > 36, 500);
        checkTitle(rows.longRow);
        QTRY_COMPARE_WITH_TIMEOUT(rows.group->height(), rows.longRow->height() + 74, 500);
    }

    void scrollAreaContent()
    {
        // HotspotPage nests the connection group in a vertically scrollable
        // content widget, with a following control and stretch below it.
        QScrollArea area;
        area.setWidgetResizable(true);
        area.setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        auto *content = new QWidget;
        auto *layout = new QVBoxLayout(content);
        layout->setContentsMargins(0, 0, 0, 0);
        auto *group = new SettingsGroup;
        auto *row = new NextPageWidget;
        row->setTitle(longSsid);
        group->appendItem(row);
        layout->addWidget(group);
        auto *following = new QLabel(QStringLiteral("Following control"));
        layout->addWidget(following);
        layout->addStretch();
        area.setWidget(content);
        area.resize(220, 300);
        area.show();
        QVERIFY(QTest::qWaitForWindowExposed(&area));
        QTRY_VERIFY_WITH_TIMEOUT(row->height() > 36, 500);
        QTRY_COMPARE_WITH_TIMEOUT(group->height(), row->height(), 500);
        checkTitle(row);
        QVERIFY(following->y() > group->geometry().bottom());
        QCOMPARE(area.horizontalScrollBar()->maximum(), 0);
        area.resize(420, 300);
        QTRY_COMPARE_WITH_TIMEOUT(row->height(), 36, 500);
        QTRY_COMPARE_WITH_TIMEOUT(group->height(), 36, 500);
    }
};

QTEST_MAIN(SettingItemsTest)
#include "tst_settingitems.moc"
