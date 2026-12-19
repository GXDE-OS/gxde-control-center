#include <QtTest>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <memory>
#include <pwd.h>
#include <unistd.h>

#include "modules/display/vncremote.h"

class VncCredentialsTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init()
    {
        m_home.reset(new QTemporaryDir);
        QVERIFY(m_home->isValid());
        qputenv("HOME", m_home->path().toUtf8());
    }

    void createsRemminaCompatibleWayvncConfig()
    {
        const QString configDir = m_home->filePath(".config/GXDE/wayvnc");
        const QString configPath = configDir + QStringLiteral("/config");
        const QString keyPath = configDir + QStringLiteral("/rsa_key.pem");

        // Simulate an old RSA-AES config that Remmina cannot negotiate.
        QVERIFY(QDir().mkpath(configDir));
        QFile oldConfig(configPath);
        QVERIFY(oldConfig.open(QIODevice::WriteOnly));
        oldConfig.write("enable_auth=true\nrelax_encryption=false\nrsa_private_key_file=legacy\n");
        oldConfig.close();
        QFile oldKey(keyPath);
        QVERIFY(oldKey.open(QIODevice::WriteOnly));
        oldKey.write("legacy");
        oldKey.close();

        QVERIFY(dcc::display::vnc::prepareWayvncCredentials(QStringLiteral("test-password")));
        QVERIFY(QFile::exists(configPath));
        QVERIFY(!QFile::exists(keyPath));

        QFile config(configPath);
        QVERIFY(config.open(QIODevice::ReadOnly));
        const QByteArray content = config.readAll();
        QVERIFY(content.contains("address=0.0.0.0"));
        QVERIFY(content.contains("enable_auth=true"));
        QVERIFY(content.contains("relax_encryption=true"));
        const struct passwd *pw = getpwuid(getuid());
        QVERIFY(pw != nullptr);
        QCOMPARE(dcc::display::vnc::userName(), QString::fromUtf8(pw->pw_name));
        QVERIFY(content.contains(QByteArray("username=") + pw->pw_name));
        QVERIFY(content.contains("password=test-password"));
        QVERIFY(!content.contains("rsa_private_key_file"));

        const QFile::Permissions expected = QFile::ReadOwner | QFile::WriteOwner;
        QCOMPARE(QFile::permissions(configPath) & expected, expected);
    }

    void rejectsMultilinePassword()
    {
        QVERIFY(!dcc::display::vnc::prepareWayvncCredentials(QStringLiteral("bad\npassword")));
    }

private:
    std::unique_ptr<QTemporaryDir> m_home;
};

QTEST_APPLESS_MAIN(VncCredentialsTest)
#include "tst_vnccredentials.moc"
