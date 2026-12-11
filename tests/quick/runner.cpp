#include "../../src/quick/themeiconprovider.h"
#include <QQmlContext>
#include <QQmlEngine>
#include <QtQuickTest/quicktest.h>

class Setup : public QObject
{
    Q_OBJECT
public Q_SLOTS:
    void qmlEngineAvailable(QQmlEngine *engine)
    {
        engine->addImageProvider("theme", new dcc::quick::ThemeIconProvider);
        engine->rootContext()->setContextProperty("screenshotPrefix",
                                                  qEnvironmentVariable("DCC_SCREENSHOT_PREFIX"));
    }
};

QUICK_TEST_MAIN_WITH_SETUP(setting_items, Setup)
#include "runner.moc"
