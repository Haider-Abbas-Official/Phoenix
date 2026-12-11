#include <QSqlQuery>
#include "mainwindow.h"
#include "dns.h"
#include "storage.h"
#include <QtTest>
#include <QComboBox>
#include <QPushButton>
#include <QTemporaryDir>
#include <QLineEdit>
#include <QTableWidget>
#include <QStackedWidget>
#include <QProcess>
#include <QLabel>
#include <QSqlDatabase>

class InterfaceTest : public QObject {
    Q_OBJECT
private slots:
    void navigationAndTools() {
        QTemporaryDir fixture;
        QVERIFY(Storage::open(fixture.path()));
        QVERIFY(Storage::importLegacy());
        MainWindow window(nullptr,fixture.path());
        if(qEnvironmentVariableIsSet("PHOENIX_UI_PREVIEW")) window.resize(1344,716);
        window.show();
        const auto button=[&](const char *id){return window.findChild<QPushButton*>(id);};
        auto pages=window.findChild<QStackedWidget*>("stackedWidget");
        auto click=[&](const char *id,const char *page) {
            auto item=button(id); QVERIFY(item); item->click();
            QCOMPARE(pages->currentWidget()->objectName(),QString(page));
            if (qEnvironmentVariableIsSet("PHOENIX_UI_PREVIEW")) { QTest::qWait(280); window.grab().save(QString(page)+"-review.png"); }
        };
        click("pushButton_5","anti"); click("pushButton_22","anti_qrt"); click("pushButton_26","logs");
        click("settingsNav","settings");
        QSignalSpy request(&window,&MainWindow::elevationRequested);
        button("pushButton_32")->click(); button("pushButton_30")->click();
        QCOMPARE(request.count(),isAdministrator() ? 0 : 1);
        QVERIFY(Storage::value("admin-access").toBool());
        button("pushButton_32")->click();
        button("pushButton_33")->click(); button("pushButton_30")->click(); QVERIFY(Storage::value("autoask-pass").toBool());
        button("pushButton_29")->click(); QVERIFY(!Storage::value("autoask-pass").toBool());
        button("themeToggle")->click(); QVERIFY(Storage::value("light-theme").toBool());
        if (qEnvironmentVariableIsSet("PHOENIX_UI_PREVIEW")) { QTest::qWait(220); window.grab().save("settings-light.png"); }
        button("themeToggle")->click(); QVERIFY(!Storage::value("light-theme").toBool());
        click("profileNav","user");
        window.findChild<QLineEdit*>("lineEdit_3")->setText("fixture");
        window.findChild<QLineEdit*>("lineEdit_4")->setText("fixture password");
        button("pushButton_35")->click();
        click("pushButton_8","vault"); click("pushButton_10","vault_password");
        window.findChild<QLineEdit*>("lineEdit")->setText("Test");
        window.findChild<QLineEdit*>("lineEdit_2")->setText("Example");
        button("pushButton_14")->click(); QCOMPARE(Storage::credentialCount(),1);
        if(qEnvironmentVariableIsSet("PHOENIX_UI_PREVIEW")) window.grab().save("password-manager.png");
        click("pushButton_8","vault");
        if(qEnvironmentVariableIsSet("PHOENIX_UI_PREVIEW")) window.grab().save("vault-overview.png");
        click("pushButton_11","vault_files");
        click("pushButton_7","clean");
        QDir dir(fixture.path());
        QVERIFY(dir.mkpath("scratch"));
        QFile junk(dir.filePath("scratch/example.tmp")); QVERIFY(junk.open(QIODevice::WriteOnly)); junk.write("fixture"); junk.close();
        {
            auto db=QSqlDatabase::addDatabase("QSQLITE","fixturePaths");
            db.setDatabaseName(dir.filePath("ProgramFiles/DataFiles/JunkPaths.sqlite"));
            QVERIFY(db.open());
            QSqlQuery query(db);
            QVERIFY(query.exec("CREATE TABLE paths(category INTEGER,path TEXT)"));
            query.prepare("INSERT INTO paths VALUES(1,?)");
            query.addBindValue(dir.filePath("scratch"));
            QVERIFY(query.exec());
        }
        QSqlDatabase::removeDatabase("fixturePaths");
        button("pushButton_17")->click(); QTRY_VERIFY(button("pushButton_18")->isEnabled());
        if(qEnvironmentVariableIsSet("PHOENIX_UI_PREVIEW")) window.grab().save("cleaner-analysis.png");
        button("pushButton_18")->click(); QVERIFY(!junk.exists());
        click("pushButton_9","dns");
        auto table=window.findChild<QTableWidget*>("tableWidget_2");
        QCOMPARE(table->rowCount(),Storage::dnsPresets().size());
        QCOMPARE(table->horizontalHeaderItem(0)->text(),QString("Provider"));
        QCOMPARE(table->item(0,0)->text(),Storage::dnsPresets().first().first());
        table->selectRow(0);
        QCOMPARE(table->currentRow(),0);
        QTRY_VERIFY_WITH_TIMEOUT(button("pushButton_27")->isEnabled(),25000);
        if (qEnvironmentVariableIsSet("PHOENIX_UI_PREVIEW")) { QTest::qWait(230); window.grab().save("dns-after-cleaner.png"); }
        if(qEnvironmentVariableIsSet("PHOENIX_UI_PREVIEW")){
            auto picker=window.findChild<QComboBox*>("adapterPicker");
            if(picker->count()){
                for(QString theme: {QString("dark"),QString("light")}){
                    QTest::qWait(400);
                    QTRY_VERIFY(picker->isEnabled());
                    picker->showPopup();
                    QTest::qWait(200);
                    qInfo()<<theme<<picker->isVisible()<<picker->count()<<picker->view()->isHidden()<<picker->view()->window()->isVisible()<<picker->view()->parentWidget()->isVisible()<<pages->currentWidget()->objectName();
                    QVERIFY2(picker->view()->isVisible(),qPrintable(theme));
                    QVERIFY(picker->view()->window()->grab().save("adapter-list-"+theme+".png"));
                    QTest::keyClick(picker->view(),Qt::Key_Escape);
                    QTRY_VERIFY(!picker->view()->isVisible());
                    button("themeToggle")->click();
                }
            }
        }
        click("pushButton_6","home");
        if (qEnvironmentVariableIsSet("PHOENIX_UI_PREVIEW")) { QTest::qWait(220); window.grab().save("dashboard-dark.png"); }
        click("pushButton_8","vault");click("lockSession","user");
        click("pushButton_8","vault");button("pushButton_10")->click();QCOMPARE(pages->currentWidget()->objectName(),QString("vault"));
        QVERIFY(window.close());
        QSqlDatabase::database().close(); QSqlDatabase::removeDatabase(QSqlDatabase::defaultConnection);
    }
    void dnsFixture() {
        const QString mock=R"(
        $global:addresses=@('192.0.2.3')
        function Get-DnsClientServerAddress { param($InterfaceIndex,$AddressFamily,$ErrorAction)
          if($InterfaceIndex -ne 12 -or $AddressFamily -ne 'IPv4'){throw 'Wrong adapter'}
          [pscustomobject]@{ServerAddresses=$global:addresses}
        }
        function Set-DnsClientServerAddress { param([Parameter(ValueFromPipeline)]$InputObject,[string[]]$ServerAddresses,[switch]$ResetServerAddresses)
          process { if($ResetServerAddresses){$global:addresses=@('192.0.2.3')}else{$global:addresses=$ServerAddresses} }
        }
        )";
        for (const auto &test : QList<QPair<QString,QByteArray>>{
            {"","192.0.2.3"},
            {"$adapter | Set-DnsClientServerAddress -ErrorAction Stop -ServerAddresses @('192.0.2.1','192.0.2.2')","192.0.2.2"},
            {"$adapter | Set-DnsClientServerAddress -ErrorAction Stop -ResetServerAddresses","192.0.2.3"}}) {
            QProcess p;
            p.start("powershell.exe",{"-NoProfile","-NonInteractive","-Command",mock+dnsCommand(12,test.first)});
            QVERIFY(p.waitForFinished(20000));
            QVERIFY2(p.exitCode()==0,p.readAllStandardError().constData());
            QVERIFY(p.readAllStandardOutput().contains(test.second));
        }
    }
};
QTEST_MAIN(InterfaceTest)
#include "interface.moc"
