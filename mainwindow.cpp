#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <dwmapi.h>
#undef interface
#include "mainwindow.h"
#include "appearance.h"
#include "illustrations.h"
#include <QPropertyAnimation>
#include <QGraphicsOpacityEffect>
#include <QAbstractItemView>
#include <QCloseEvent>
#include <QStorageInfo>

#include "quarantine.h"
#include "storage.h"
#include <QFutureWatcher>
#include <QProgressDialog>
#include <QTimer>
#include <QEventLoop>
#include <atomic>
#include "ui_mainwindow.h"

#include "vault.h"
#include "profile.h"
#include "JunkCleaner.hpp"
#include "Utility.hpp"
#include "scanner.h"
#include "dns.h"


#include<fstream>
#include<filesystem>
#include<iostream>
#include <ctime>
#include <QDir>
#include <QApplication>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QUrl>
#include <QString>
#include <QFileSystemModel>
#include <QTableView>
#include <QProcess>
#include <QNetworkInterface>
#include <QThread>
#include <QtConcurrent>
#include <QMessageBox>

using namespace std;


//-----------------GLOBAL VARIABLES------------------------

QString AppPath;
QString ProgramFiles;
QString DataFiles;
QString VFolder;
QString QFolder;

string path;
string dpath;
string vfolder;
QByteArray VaultKey;
QByteArray legacyPassword;

bool SuperSecure = false;

bool Authorize = false;







static bool syncStartup(bool enabled)
{
    auto roaming=qEnvironmentVariable("APPDATA");
    if (roaming.isEmpty()) return false;
    auto shortcut=QDir(roaming).filePath("Microsoft/Windows/Start Menu/Programs/Startup/PhoenixSecurity.lnk");
    const auto executable=QCoreApplication::applicationFilePath();
    QFileInfo info(shortcut);
    if (info.exists()) {
        bool owned=info.symLinkTarget().compare(executable,Qt::CaseInsensitive)==0;
        if (enabled) return owned;
        return !owned || QFile::remove(shortcut);
    }
    return !enabled || QFile::link(executable,shortcut);
}

MainWindow::MainWindow(QWidget *parent, const QString &dataRoot):QMainWindow(parent),ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    installIllustrations(this);
    this->setWindowTitle("Phoenix Security");
    setWindowIcon(QIcon(":/phoenix.ico"));
    resize(1248,791);
    centralWidget()->layout()->setContentsMargins(0,0,0,0);
    centralWidget()->layout()->setSpacing(0);
    ui->sidebar->setFixedWidth(219);
    setMinimumSize(780,580);
    auto theme = [this](bool light) {
        applyAppearance(light);
        const BOOL dark=!light; const COLORREF caption=light?RGB(244,245,250):RGB(21,25,35);
        DwmSetWindowAttribute(reinterpret_cast<HWND>(winId()),20,&dark,sizeof(dark));
        DwmSetWindowAttribute(reinterpret_cast<HWND>(winId()),35,&caption,sizeof(caption));
        ui->themeToggle->setText(light ? "Dark theme" : "Light theme");
    };
    theme(Storage::value("light-theme").toBool());
    connect(findChild<QPushButton*>("lockSession"),&QPushButton::clicked,this,[this]{
        if(Authorize && ui->pushButton_13->isChecked()){
            const auto errors=transformVault(VFolder,VaultKey,false,SuperSecure,legacyPassword);
            if(!errors.isEmpty()){QMessageBox::warning(this,"Vault","Could not lock: "+errors.join(", "));return;}
        }
        Authorize=false;VaultKey.fill(0);VaultKey.clear();legacyPassword.fill(0);legacyPassword.clear();
        ui->pushButton_13->setChecked(false);ui->pushButton_13->setText("Unlock files");ui->label_42->setText("Locked");
        ui->tableWidget->setRowCount(0);ui->lineEdit->clear();ui->lineEdit_2->clear();
        ui->label_44->setText("Locked");ui->label_43->clear();ui->label_55->clear();
        for(auto value:{ui->label_65,ui->label_66,ui->label_67,ui->label_68})value->setText("—");
        ui->pushButton_4->click();
    });
    connect(ui->themeToggle,&QPushButton::clicked,this,[this,theme]{
        bool light = !Storage::value("light-theme").toBool();
        if (Storage::save("light-theme",light)) theme(light);
    });
    connect(ui->settingsNav,&QPushButton::clicked,ui->pushButton_3,&QPushButton::click);
    connect(ui->profileNav,&QPushButton::clicked,ui->pushButton_4,&QPushButton::click);
    int iconIndex=0;
    for (auto item : {ui->pushButton_6,ui->pushButton_5,ui->pushButton_8,ui->pushButton_7,ui->pushButton_9}) {
        item->setIcon(navigationIcon(iconIndex++));
        item->setIconSize(QSize(21,21));
    }
    ui->settingsNav->setIcon(QIcon(":/GUI/rail-settings.png"));
    ui->profileNav->setIcon(QIcon(":/GUI/rail-profile.png"));
    ui->themeToggle->setIcon(QIcon(":/GUI/rail-theme.png"));
    for (auto button : findChildren<QPushButton*>()) button->setCursor(Qt::PointingHandCursor);
    for (auto toggle : {ui->pushButton_38,ui->pushButton_39,ui->pushButton_40,ui->pushButton_41}) toggle->setChecked(true);
    for (auto table : {ui->tableWidget,ui->tableWidget_2}) {
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->setSelectionBehavior(QAbstractItemView::SelectRows);
        table->setSelectionMode(QAbstractItemView::SingleSelection);
        table->verticalHeader()->hide();
    }
    ui->pushButton_18->setEnabled(false);
    ui->stackedWidget->layout()->setContentsMargins(0,0,0,0);
    connect(ui->stackedWidget,&QStackedWidget::currentChanged,this,[this]{
        auto page=ui->stackedWidget->currentWidget();
        auto effect=new QGraphicsOpacityEffect(page);
        page->setGraphicsEffect(effect);
        auto fade=new QPropertyAnimation(effect,"opacity",effect);
        fade->setDuration(180); fade->setStartValue(.25); fade->setEndValue(1.);
        connect(fade,&QPropertyAnimation::finished,page,[page,effect]{
            if(page->graphicsEffect()==effect) effect->setEnabled(false);
            page->update();
        });
        fade->start();
        ui->pushButton_6->setChecked(page==ui->home);
        ui->pushButton_5->setChecked(page==ui->anti || page==ui->anti_qrt);
        ui->pushButton_8->setChecked(page==ui->vault || page==ui->vault_files || page==ui->vault_password);
        ui->pushButton_7->setChecked(page==ui->clean);
        ui->pushButton_9->setChecked(page==ui->dns);
        ui->settingsNav->setCheckable(true); ui->settingsNav->setChecked(page==ui->settings);
        ui->profileNav->setCheckable(true); ui->profileNav->setChecked(page==ui->user);
    });

    //-----------------FOLDER AND FILE SETUP------------------------

    ui->stackedWidget->setCurrentWidget(ui->home);
    ui->pushButton_6->click();

    AppPath = dataRoot.isEmpty() ? QCoreApplication::applicationDirPath() : dataRoot;
    ProgramFiles = AppPath + "/ProgramFiles";
    DataFiles = ProgramFiles + "/DataFiles";
    VFolder = AppPath + "/Vault";
    QFolder = AppPath + "/Quarantine";

    path = ProgramFiles.toStdString();
    dpath = DataFiles.toStdString();
    vfolder = VFolder.toStdString();

    QDir myDir;

    myDir.setPath(ProgramFiles);
    if(!myDir.exists()){myDir.mkpath(".");}
    myDir.setPath(DataFiles);
    if(!myDir.exists()){myDir.mkpath(".");}
    myDir.setPath(VFolder);
    if(!myDir.exists()){myDir.mkpath(".");}
    myDir.setPath(QFolder);
    if(!myDir.exists()){myDir.mkpath(".");}


    //-----------------Settings Setup------------------------
    try {
        if(Storage::value("supersecure").toBool())
            SuperSecure = true;

        if(Storage::value("autoask-pass").toBool())
            ui->stackedWidget->setCurrentWidget(ui->user);
        if(Storage::value("autoclear-logs").toBool()){
            time_t t = time(0);
            tm* now = localtime(&t);
            int day = now->tm_mday;

            if(day % 10  == 0){
                Storage::clearLogs();
            }
        }
        if (!syncStartup(Storage::value("startup").toBool())) Storage::log("Windows startup shortcut could not be updated.");

    }
    catch (...){};


    //-----------------DNS Interface Setup------------------------


    connect(ui->adapterPicker,&QComboBox::activated,this,[this]{ refreshDns(0); });
    QList<QNetworkInterface> interfaces = QNetworkInterface::allInterfaces();

    foreach (QNetworkInterface interface, interfaces)
    {
        bool isActive =
            interface.flags().testFlag(QNetworkInterface::IsUp)
            &&
            interface.flags().testFlag(QNetworkInterface::IsRunning)
            &&
            !interface.flags().testFlag(QNetworkInterface::IsLoopBack);

        if (isActive)
        {
            for (auto address : interface.addressEntries()) if (address.ip().protocol()==QAbstractSocket::IPv4Protocol) {
                ui->adapterPicker->addItem(interface.humanReadableName(),interface.index()); break;
            }
        }
    }

}

//-----------------Utility Functions------------------------

void MainWindow::ShowPasswordTable()
{
    try {
        auto arr = Storage::credentials(VaultKey);
        int row = arr.size();

        ui->tableWidget->setRowCount(row);
        ui->tableWidget->setColumnCount(2);
        ui->tableWidget->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        ui->tableWidget->verticalHeader()->setDefaultSectionSize(40);

        ui->tableWidget->setHorizontalHeaderLabels({"Title","Password"});
        ui->tableWidget->setShowGrid(false);
        ui->tableWidget->setAlternatingRowColors(true);
        row=0;
        for(const auto &j : arr)
        {
            auto *titleItem = new QTableWidgetItem(j.title);
            titleItem->setData(Qt::UserRole,j.id);
            auto *passItem = new QTableWidgetItem(QString(8,QChar(0x2022)));
            passItem->setData(Qt::UserRole,j.password);
            ui->tableWidget->setItem(row,0,titleItem);
            ui->tableWidget->setItem(row,1,passItem);

            row++;
        }


    } catch (...) { ui->tableWidget->setRowCount(0); }
}

void MainWindow::ShowDNSTable()
{
    auto *table=ui->tableWidget_2;
    const auto presets=Storage::dnsPresets();
    const int selected=table->currentRow();
    table->setColumnCount(5);
    table->setHorizontalHeaderLabels({"Provider","Primary IPv4","Secondary IPv4","Description","Status"});
    table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft|Qt::AlignVCenter);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(3,QHeaderView::Stretch);
    table->horizontalHeader()->setHighlightSections(false);
    table->setShowGrid(false);
    table->setAlternatingRowColors(false);
    table->setRowCount(presets.size());
    for (int row=0;row<presets.size();++row) {
        for (int col=0;col<4;++col) {
            const auto value=presets.at(row).value(col);
            auto *item=new QTableWidgetItem(value);
            item->setToolTip(value);
            table->setItem(row,col,item);
        }
    }
    for(int row=0;row<table->rowCount();++row) table->setItem(row,4,new QTableWidgetItem("—"));
    table->verticalHeader()->setMinimumSectionSize(36);
    table->verticalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    if(selected>=0 && selected<presets.size()) table->selectRow(selected);
}

void MainWindow::ShowFiles(QString address)
{
    static QFileSystemModel *model = new QFileSystemModel(this);

    model->setRootPath(address);
    model->setFilter(QDir::Files | QDir::NoDotAndDotDot);

    ui->tableView->setModel(model);
    ui->tableView->setRootIndex(model->index(address));

    ui->tableView->hideColumn(2);
    auto header=ui->tableView->horizontalHeader();
    header->setStretchLastSection(false);
    header->setSectionResizeMode(0,QHeaderView::Stretch);
    header->setSectionResizeMode(1,QHeaderView::ResizeToContents);
    header->setSectionResizeMode(3,QHeaderView::ResizeToContents);
    header->setMinimumSectionSize(110);

}

void MainWindow::ShowQFiles(QString address)
{
    static QFileSystemModel *model = new QFileSystemModel(this);

    model->setRootPath(address);
    model->setFilter(QDir::Files | QDir::NoDotAndDotDot);

    ui->tableView_2->setModel(model);
    ui->tableView_2->setRootIndex(model->index(address));

    ui->tableView_2->hideColumn(2);
    auto view=ui->tableView_2;
    view->verticalHeader()->hide();
    view->verticalHeader()->setDefaultSectionSize(40);
    view->setShowGrid(false);
    view->setWordWrap(false);
    view->setAlternatingRowColors(true);
    view->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    view->horizontalHeader()->setSectionResizeMode(0,QHeaderView::Stretch);

}

void MainWindow::ShowLogs()
{
    ui->textBrowser->clear();

    ui->textBrowser->setPlainText(Storage::logs().join("\n"));
}

struct VaultInfo
{
    int passwords=0;
    int documents=0;
    int photos=0;
    int other=0;

    void Getinfo()
    {
        Utility U;
        vector<string> files = U.FileIterator(vfolder);
        int total = files.size();
        string ext;

        for(string f: files)
        {
            auto dotPos = f.find_last_of(".");

            if (dotPos != string::npos)
                ext = f.substr(dotPos + 1);

            if(ext == "jpg" || ext == "jpeg" || ext == "png" || ext == "gif" || ext == "webp")
                photos++;
            if(ext == "pdf" || ext == "docx" || ext == "txt" || ext == "pptx" || ext == "xlsx")
                documents++;
        }

        other = total - photos - documents;

        passwords = Storage::credentialCount();
    }
};


//-----------------BUTTONS------------------------

void MainWindow::on_pushButton_6_clicked()
{ui->stackedWidget->setCurrentWidget(ui->home);
    if (auto status=findChild<QLabel*>("toolStatus0")) status->setText(Authorize ? QString("%1 saved %2").arg(Storage::credentialCount()).arg(Storage::credentialCount()==1?"login":"logins") : "Vault locked");
    if (auto status=findChild<QLabel*>("toolStatus1")) status->setText(ui->label_49->text().isEmpty() ? "Ready to analyze" : "Analysis available");
    if (auto status=findChild<QLabel*>("toolStatus2")) status->setText(ui->adapterPicker->currentText().isEmpty() ? "IPv4 DNS" : ui->adapterPicker->currentText());

    ui->pushButton_6->setChecked(true);

    ui->pushButton_5->setChecked(false);
    ui->pushButton_7->setChecked(false);
    ui->pushButton_8->setChecked(false);
    ui->pushButton_9->setChecked(false);
}

void MainWindow::on_pushButton_5_clicked()
{ui->stackedWidget->setCurrentWidget(ui->anti);
    ui->pushButton_5->setChecked(true);

    ui->pushButton_6->setChecked(false);
    ui->pushButton_7->setChecked(false);
    ui->pushButton_8->setChecked(false);
    ui->pushButton_9->setChecked(false);

    ui->pushButton_20->click();
}

void MainWindow::on_pushButton_8_clicked()
{ui->stackedWidget->setCurrentWidget(ui->vault);
    ui->pushButton_8->setChecked(true);

    ui->pushButton_5->setChecked(false);
    ui->pushButton_7->setChecked(false);
    ui->pushButton_6->setChecked(false);
    ui->pushButton_9->setChecked(false);

    ui->label_53->setText("");
    ui->label_54->setText("");

    auto drive=QStorageInfo(VFolder);
    auto used=drive.bytesTotal()-drive.bytesAvailable();
    findChild<QProgressBar*>("volumeMeter")->setValue(drive.bytesTotal()>0?int(100.*used/drive.bytesTotal()):0);
    findChild<QLabel*>("volumeInfo")->setText(drive.isReady()?QString("%1 GB free on drive").arg(drive.bytesAvailable()/1e9,0,'f',1):"Storage unavailable");
    findChild<QProgressBar*>("accessMeter")->setValue(Authorize?100:0);
    findChild<QLabel*>("accessInfo")->setText(Authorize?QString("%1 credentials stored").arg(Storage::credentialCount()):"Sign in to unlock");
    findChild<QPushButton*>("lockSession")->setEnabled(Authorize);
    if(auto badge=findChild<QLabel*>("statusBadge3")) badge->setText(Authorize?"●  Unlocked":"●  Locked");
    if(Authorize)
    {
        VaultInfo V;
        V.Getinfo();
        ui->label_65->setText(QString::number(V.passwords)+(V.passwords==1?" login":" logins"));
        ui->label_66->setText(QString::number(V.documents)+(V.documents==1?" file":" files"));
        ui->label_67->setText(QString::number(V.photos)+(V.photos==1?" item":" items"));
        ui->label_68->setText(QString::number(V.other)+(V.other==1?" file":" files"));
    }

}

void MainWindow::on_pushButton_7_clicked()
{ui->stackedWidget->setCurrentWidget(ui->clean);
    ui->pushButton_7->setChecked(true);

    ui->pushButton_5->setChecked(false);
    ui->pushButton_6->setChecked(false);
    ui->pushButton_8->setChecked(false);
    ui->pushButton_9->setChecked(false);
}

void MainWindow::on_pushButton_9_clicked()
{ui->stackedWidget->setCurrentWidget(ui->dns);
    ui->pushButton_9->setChecked(true);
    ui->pushButton_5->setChecked(false);
    ui->pushButton_7->setChecked(false);
    ui->pushButton_8->setChecked(false);
    ui->pushButton_6->setChecked(false);



    refreshDns(0);


    ShowDNSTable();

}






void MainWindow::on_pushButton_3_clicked()
{
    ui->stackedWidget->setCurrentWidget(ui->settings);

    ui->pushButton_32->setText(isAdministrator() ? "Request administrator privileges at startup  ·  Currently elevated" : "Request administrator privileges at startup");
    ui->pushButton_31->setChecked(Storage::value("startup").toBool());
    ui->pushButton_32->setChecked(Storage::value("admin-access").toBool());
    ui->pushButton_33->setChecked(Storage::value("autoask-pass").toBool());
    ui->pushButton_34->setChecked(Storage::value("autoclear-logs").toBool());
    ui->pushButton_37->setChecked(Storage::value("supersecure").toBool());

}

void MainWindow::on_pushButton_4_clicked()
{ui->stackedWidget->setCurrentWidget(ui->user);}

void MainWindow::on_pushButton_clicked()
{ui->stackedWidget->setCurrentWidget(ui->anti);
    ui->pushButton_5->click();}

void MainWindow::on_pushButton_2_clicked()
{ui->stackedWidget->setCurrentWidget(ui->logs);
    ShowLogs();}

void MainWindow::on_pushButton_22_clicked()
{ui->stackedWidget->setCurrentWidget(ui->anti_qrt);
    ShowQFiles(QFolder);
    ui->label_58->clear();
}

//Password
void MainWindow::on_pushButton_10_clicked()
{
    if(!Authorize){
        ui->label_53->setText("Access Denied");
        ui->label_54->setText("To access Vault Passwords, Login to your Profile");

        return;
    }

    ui->stackedWidget->setCurrentWidget(ui->vault_password);
    ShowPasswordTable();
    ui->lineEdit->setProperty("editingId",0);
    ui->lineEdit->clear();
    ui->lineEdit_2->clear();
}

//Files
void MainWindow::on_pushButton_11_clicked()
{
    if(!Authorize){
        ui->label_53->setText("Access Denied");
        ui->label_54->setText("To access Vault Files, Login to your Profile");

        return;
    }

    if(Authorize){
        ui->stackedWidget->setCurrentWidget(ui->vault_files);
        ShowFiles(VFolder);
    }

}



//*********************Vault Password****************************


//------SAVE-------
void MainWindow::on_pushButton_14_clicked()
{
    QString title = ui->lineEdit->text();
    QString password = ui->lineEdit_2->text();

    if((title.trimmed() == "") || (password.trimmed() == ""))
        ui->label_15->setText("Invalid Input !");

    else
    {
        ui->label_15->setText("");
        auto id = ui->lineEdit->property("editingId").toLongLong();
        if (!Storage::saveCredential(VaultKey,title,password,id)) { ui->label_15->setText("Save failed"); return; }
        ui->lineEdit->setProperty("editingId",0);
        ShowPasswordTable();
        ui->lineEdit->clear();
        ui->lineEdit_2->clear();
    }

}

//------EDIT-------
void MainWindow::on_pushButton_15_clicked()
{
    int CRow = ui->tableWidget->currentRow();

    if(CRow >= 0)
    {
        QString t = ui->tableWidget->item(CRow, 0)->text();
        QString p = ui->tableWidget->item(CRow, 1)->data(Qt::UserRole).toString();

        ui->lineEdit->setText(t);
        ui->lineEdit_2->setText(p);

        ui->lineEdit->setProperty("editingId",ui->tableWidget->item(CRow,0)->data(Qt::UserRole));
    }
}


//------DEL-------
void MainWindow::on_pushButton_16_clicked()
{
    int CRow = ui->tableWidget->currentRow();

    if(CRow >= 0)
    {
        QString t = ui->tableWidget->item(CRow, 0)->text();

        if (!Storage::deleteCredential(ui->tableWidget->item(CRow,0)->data(Qt::UserRole).toLongLong())) { ui->label_15->setText("Delete failed"); return; }
        ui->lineEdit->setProperty("editingId",0);
        ShowPasswordTable();
    }
}





//********************* Vault Files ****************************

void MainWindow::on_pushButton_12_clicked()
{
    QDesktopServices::openUrl(QUrl::fromLocalFile(VFolder));
}




string MainWindow::FilenamesFromTable(int row)
{
    QFileSystemModel *model = qobject_cast<QFileSystemModel*>(ui->tableView->model());
    QModelIndex rootIndex = ui->tableView->rootIndex();

    QModelIndex index = model->index(row, 0, rootIndex);
    QString fileName = model->fileName(index);

    return fileName.toStdString();
}

void MainWindow::on_pushButton_13_clicked(bool checked)
{
    if (!Authorize) return;
    auto errors = transformVault(VFolder, VaultKey, checked, SuperSecure, legacyPassword);
    ui->pushButton_13->setText(checked ? "Lock files" : "Unlock files");
    ui->label_42->setText(errors.isEmpty() ? (checked ? "Decrypted" : "Encrypted") : "Incomplete");
    ui->label_55->setText(errors.isEmpty() ? QString() : "Could not process: " + errors.join(", "));
}

//********************* Settings ****************************

void MainWindow::on_pushButton_30_clicked()
{

    QVariantMap options{{"startup",ui->pushButton_31->isChecked()},{"admin-access",ui->pushButton_32->isChecked()},
                        {"autoask-pass",ui->pushButton_33->isChecked()},{"autoclear-logs",ui->pushButton_34->isChecked()},
                        {"supersecure",ui->pushButton_37->isChecked()}};
    if (Storage::saveOptions(options)) {
        if (!syncStartup(options.value("startup").toBool())) QMessageBox::warning(this,"Startup","Windows could not update the startup shortcut.");
        SuperSecure = options.value("supersecure").toBool();
        if (options.value("admin-access").toBool() && !isAdministrator()) emit elevationRequested();
    }
    else QMessageBox::warning(this,"Settings","Could not save settings.");
}

void MainWindow::on_pushButton_29_clicked()
{
    if (Storage::saveOptions({{"startup",false},{"admin-access",false},{"autoask-pass",false},
                              {"autoclear-logs",false},{"supersecure",false}})) SuperSecure = false;
    else QMessageBox::warning(this,"Settings","Could not reset settings.");
    syncStartup(Storage::value("startup").toBool());
    on_pushButton_3_clicked();
}

//********************* User Login ****************************


void MainWindow::on_pushButton_35_clicked()
{
    const QString user = ui->lineEdit_3->text();
    const QString pass = ui->lineEdit_4->text();
    if (user.isEmpty() || pass.isEmpty()) return;
    auto key = authenticateProfile(ProgramFiles,user,pass);
    if (!key.isEmpty()) {
        VaultKey = key;
        Authorize = true;
        legacyPassword = pass.toUtf8();
        ui->lineEdit_4->clear();
        ui->label_44->setText("Authorized");
        ui->label_43->setText("Access granted");
    } else {
        ui->label_43->setText("Login or vault migration failed");
    }
}

//********************* Junk Cleaner ****************************

JunkCleaner J;

void MainWindow::on_pushButton_17_clicked()
{
    ui->pushButton_17->setEnabled(false);

    ui->pushButton_18->setEnabled(false);
    ui->progressBar->show();
    ui->progressBar->setRange(0,0);
    const auto paths=dpath+"/JunkPaths.sqlite";
    auto watcher=new QFutureWatcher<JunkCleaner>(this);
    connect(watcher,&QFutureWatcher<JunkCleaner>::finished,this,[this,watcher]{
    J=watcher->result(); watcher->deleteLater();
    if(!J.pathsLoaded){
        ui->progressBar->hide();
        ui->pushButton_17->setEnabled(true);
        findChild<QLabel*>("cleanSummary")->setText("Cannot read the cleanup path database.");
        return;
    }
    ui->progressBar->setRange(0,100);
    ui->pushButton_18->setEnabled(true);

    ui->label_49->setText(QString::fromStdString(J.s1));
    ui->label_50->setText(QString::fromStdString(J.s2));
    ui->label_51->setText(QString::fromStdString(J.s3));
    ui->label_52->setText(QString::fromStdString(J.s4));
    ui->progressBar->hide();
    qint64 total=0;
    for(auto bytes:J.bytes) total+=bytes;
    auto format=[](qint64 n){return QLocale().formattedDataSize(n,1);};
    findChild<QLabel*>("cleanBadge")->setText("●  "+format(total)+" detected");
    findChild<QLabel*>("cleanSub")->setText("Storage optimizer · "+format(total)+" of unnecessary files found");
    auto updateSelection=[this,format]{
        if(!ui->pushButton_18->isEnabled()) return;
        qint64 selected=0;
        for(int i=0;i<4;++i)
            if(findChild<QPushButton*>("pushButton_"+QString::number(38+i))->isChecked()) selected+=J.bytes[i];
        findChild<QLabel*>("cleanSummary")->setText(format(selected)+" selected for optimization");
        ui->pushButton_18->setText("Clean selected ("+format(selected)+")");
    };
    for(int i=0;i<4;++i){
        int percent=total?qRound(100.*J.bytes[i]/total):0;
        findChild<QProgressBar*>("cleanShare"+QString::number(i))->setValue(percent);
        findChild<QLabel*>("cleanPercent"+QString::number(i))->setText(QString::number(percent)+"%");
        findChild<QLabel*>("label_"+QString::number(49+i))->setText(format(J.bytes[i]));
        auto b=findChild<QPushButton*>("pushButton_"+QString::number(38+i));
        if(!b->property("cleanSelectionConnected").toBool()){
            connect(b,&QPushButton::toggled,this,updateSelection);b->setProperty("cleanSelectionConnected",true);
        }
    }
    updateSelection();
    findChild<QLabel*>("cleanFooter")->setText("System drive · "+format(QStorageInfo::root().bytesAvailable())+" free");
    ui->progressBar->setValue(100);
    ui->pushButton_17->setEnabled(true);
    });
    watcher->setFuture(QtConcurrent::run([paths]{
        JunkCleaner cleaner; cleaner.loadPaths(paths); if(!cleaner.pathsLoaded) return cleaner; cleaner.loadFiles(); cleaner.loadSizes(); return cleaner;
    }));
}

void MainWindow::on_pushButton_18_clicked()
{
    bool option[4];

    option[0] = ui->pushButton_38->isChecked();
    option[1] = ui->pushButton_39->isChecked();
    option[2] = ui->pushButton_40->isChecked();
    option[3] = ui->pushButton_41->isChecked();

    int removed=0;
    if(option[0])
        removed+=J.deleteFiles(J.F1);
    if(option[1])
        removed+=J.deleteFiles(J.F2);
    if(option[2])
        removed+=J.deleteFiles(J.F3);
    if(option[3])
        removed+=J.deleteFiles(J.F4);

    ui->pushButton_18->setEnabled(false);
    Storage::log(QString("Cleaner removed %1 files").arg(removed));
    findChild<QLabel*>("cleanFooter")->setText(QString("Last cleanup: %1 files removed").arg(removed));
    findChild<QLabel*>("cleanSummary")->setText("Analyse again to refresh available space.");
    findChild<QLabel*>("cleanBadge")->setText("●  Cleanup finished");
    findChild<QLabel*>("cleanSub")->setText("Storage optimizer");
    for(int i=0;i<4;++i){
        findChild<QProgressBar*>("cleanShare"+QString::number(i))->setValue(0);
        findChild<QLabel*>("cleanPercent"+QString::number(i))->setText("—");
    }
    ui->pushButton_18->setText("Clean selected");
    ui->label_49->clear();
    ui->label_50->setText("");
    ui->label_51->setText("");
    ui->label_52->setText("");
}



//********************* DNS Changer ****************************

//--------SET DNS BUTTON---------
void MainWindow::refreshDns(int operation)
{
    if (dnsBusy) return;
    if (operation && !isAdministrator()) {
        ui->label_64->setText("Approve the Windows prompt, then select the adapter and preset again.");
        emit elevationRequested();
        return;
    }
    const int index=ui->adapterPicker->currentData().toInt();
    if (!index) { ui->label_64->setText("No active IPv4 adapter."); return; }
    QStringList servers;
    if (operation==1) {
        int row=ui->tableWidget_2->currentRow();
        if (row<0) { ui->label_64->setText("Select a DNS preset first."); return; }
        for (int col : {1,2}) {
            auto address=ui->tableWidget_2->item(row,col)->text().trimmed();
            if (!address.isEmpty()) servers << address;
        }
    }
    dnsBusy=true;
    ui->pushButton_27->setEnabled(false); ui->pushButton_28->setEnabled(false); ui->adapterPicker->setEnabled(false);
    ui->label_64->setText("Checking Windows DNS configuration…");
    auto watcher=new QFutureWatcher<DnsResult>(this);
    connect(watcher,&QFutureWatcher<DnsResult>::finished,this,[this,watcher,operation]{
        auto result=watcher->result(); watcher->deleteLater(); dnsBusy=false;
        ui->pushButton_27->setEnabled(true); ui->pushButton_28->setEnabled(true); ui->adapterPicker->setEnabled(true);
        ui->label_57->setText(result.servers.value(0,"—")); ui->label_63->setText(result.servers.value(1,"—"));
        for(int row=0;row<ui->tableWidget_2->rowCount();++row){
            auto table=ui->tableWidget_2;
            QStringList preset{table->item(row,1)->text()};
            if(!table->item(row,2)->text().isEmpty())preset<<table->item(row,2)->text();
            const bool active=result.error.isEmpty() && preset==result.servers;
            const QString provider=table->item(row,0)->text();
            QString status="Available", background, foreground;
            if(active){ status="Active"; background="#19463b"; foreground="#85dfb5"; }
            table->item(row,4)->setText(status);
            if(table->cellWidget(row,4)) table->removeCellWidget(row,4);
            if(!background.isEmpty()){
                auto cell=new QWidget;
                cell->setAutoFillBackground(true);
                cell->setBackgroundRole(QPalette::Window);
                auto line=new QHBoxLayout(cell);
                line->setContentsMargins(6,2,2,2);
                auto chip=new QLabel(status);
                chip->setStyleSheet(QString("background:%1;color:%2;border-radius:10px;padding:2px 7px;font-size:15px;").arg(background,foreground));
                line->addWidget(chip,0,Qt::AlignVCenter); line->addStretch();
                cell->setAttribute(Qt::WA_TransparentForMouseEvents);
                table->setCellWidget(row,4,cell);
            }
        }
        if(auto badge=findChild<QLabel*>("dnsResolverBadge")){
            badge->setText(result.error.isEmpty() && !result.servers.isEmpty()?"●  Active":"IPv4");
        }
        auto message=result.error.isEmpty() ? (operation ? QString("DNS configuration updated.") : QString("Current resolver: %1").arg(result.servers.join(", ").isEmpty() ? QString("No IPv4 resolver reported") : result.servers.join(", "))) : result.error;
        ui->label_64->setText(message);
        if (operation) Storage::log(ui->adapterPicker->currentText()+" · "+message);
    });
    watcher->setFuture(QtConcurrent::run([=]{return operation ? changeDns(index,servers,operation==2) : queryDns(index);}));
}

void MainWindow::on_pushButton_27_clicked() { refreshDns(1); }
void MainWindow::on_pushButton_28_clicked() { refreshDns(2); }

//---------------------QUARANTINE----------------------------

string MainWindow::FilenamesFromQTable(int row)
{
    QFileSystemModel *model = qobject_cast<QFileSystemModel*>(ui->tableView_2->model());
    QModelIndex rootIndex = ui->tableView_2->rootIndex();

    QModelIndex index = model->index(row, 0, rootIndex);
    QString fileName = model->fileName(index);

    return fileName.toStdString();
}


void MainWindow::on_pushButton_26_clicked()
{
    ui->stackedWidget->setCurrentWidget(ui->logs);
    ShowLogs();
}
void MainWindow::on_pushButton_23_clicked()
{
    QDesktopServices::openUrl(QUrl::fromLocalFile(QFolder));
}


//---Delete---
void MainWindow::on_pushButton_24_clicked()
{
    QModelIndex index = ui->tableView_2->currentIndex();
    int row = index.row();

    QString file = QString::fromStdString(FilenamesFromQTable(row));

    if (!index.isValid() || file.isEmpty()) return;
    if (QMessageBox::question(this,"Quarantine","Permanently delete this file?") != QMessageBox::Yes) return;
    if (!QFile::remove(QFolder + "/" + file)) { ui->label_58->setText("Delete failed"); return; }
    Storage::log("Deleted File From Quarantine " + file);
}

//---Restore---

void MainWindow::on_pushButton_25_clicked()
{
    QModelIndex index = ui->tableView_2->currentIndex();
    if(!index.isValid())
        return;

    int row = index.row();
    string address="", name = FilenamesFromQTable(row);


    address = originalLocation(QFolder, QString::fromStdString(name)).toStdString();
    if(address == ""){
        ui->label_58->setText("Address Not Found!");
        return;
    }

    QString NAME = QString::fromStdString(name);
    if (!QFile::rename(QFolder + "/" + NAME, QString::fromStdString(address))) {
        ui->label_58->setText("Restore failed. Check the destination and permissions.");
        return;
    }
    Storage::log("Restored File From Quarantine " + NAME);
}


//***************************************** Antivirus ************************************************

string ScanType="";

//Full Scan
void MainWindow::on_pushButton_19_clicked()
{
    ScanType = "Full";
    ui->pushButton_20->setChecked(false);
    ui->pushButton_19->setChecked(true);
}


//Quick Scan
void MainWindow::on_pushButton_20_clicked()
{
    ScanType = "Quick";
    ui->pushButton_19->setChecked(false);
    ui->pushButton_20->setChecked(true);
}


//Scan

void MainWindow::on_pushButton_21_clicked()
{
    auto progress=findChild<QProgressBar*>("scanProgress");
    auto cancel=findChild<QPushButton*>("cancelScan");
    if(progress->isVisible()) return;
    ui->pushButton_21->setEnabled(false);
    progress->setRange(0,0);
    progress->show(); cancel->show();
    ui->label_62->setText("Finding files…");
    std::atomic_bool cancelled{false};
    std::atomic_int scanned{0}, total{0};
    const bool full = ScanType == "Full";
    const QString folder = QFolder;
    const std::string signatures = dpath + "/HashData.sqlite";
    auto future = QtConcurrent::run([&cancelled, &scanned, &total, full, folder, signatures]() {
        return scanFiles(scanRoots(full), folder, signatures, cancelled, scanned, total);
    });
    QFutureWatcher<ScanResult> watcher;
    QEventLoop loop;
    connect(&watcher, &QFutureWatcher<ScanResult>::finished, &loop, &QEventLoop::quit);
    connect(cancel, &QPushButton::clicked, &loop, [&]{ cancelled = true; ui->label_62->setText("Cancelling…"); });
    QTimer timer;
    connect(&timer, &QTimer::timeout, this, [&]{
        if (total > 0 && !cancelled) {
            ui->label_62->setText("Scanning files...");
            progress->setRange(0, total);
            progress->setValue(scanned);
        }
    });

    timer.start(150);
    watcher.setFuture(future);
    if (!future.isFinished()) loop.exec();
    cancel->hide(); progress->hide(); ui->pushButton_21->setEnabled(true);
    ui->label_59->setText(QString::number(scanned));
    ui->label_60->setText(QString::number(future.result().failed));
    ui->label_61->setText(QString::number(future.result().quarantined));
    const auto result = future.result();
    QString status = cancelled ? "Scan cancelled" : "Scan completed";
    if (!result.error.isEmpty()) status = result.error;
    if (result.failed) status += QString(" (%1 failed)").arg(result.failed);
    ui->label_62->setText(status);
    Storage::log(status + QString(" — %1 scanned, %2 quarantined").arg(scanned.load()).arg(result.quarantined));
}
void MainWindow::on_pushButton_13_clicked()
{}

void MainWindow::on_pushButton_42_clicked()
{
    if (QMessageBox::question(
            this,
            "Confirm",
            "Are you sure u want the app to \ngo on default state ?\n\nAll vault files, passwords and data would be lost !"
            ) == QMessageBox::Yes)
    {
        if (!Storage::reset()) { QMessageBox::warning(this,"Reset","Database reset failed."); return; }
        QFile::remove(ProgramFiles + "/Logs.txt");
        QFile::remove(ProgramFiles + "/Password.vault");
        QFile::remove(ProgramFiles + "/Password.json");
        QFile::remove(ProgramFiles + "/User.json");
        QFile::remove(ProgramFiles + "/User.vault");
        QFile::remove(ProgramFiles + "/Quarantine.json");
        QFile::remove(ProgramFiles + "/Settings.json");

        QDir dir(QFolder);
        dir.removeRecursively();
        dir.setPath(VFolder);
        dir.removeRecursively();



        exit(0);
    }
}

// _________________________ DESTRUCTOR _________________________________

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (Authorize && ui->pushButton_13->isChecked()) {
        const auto errors = transformVault(VFolder,VaultKey,false,SuperSecure,legacyPassword);
        if (!errors.isEmpty()) {
            QMessageBox::warning(this,"Vault","Could not lock these files:\n" + errors.join("\n"));
            event->ignore();
            return;
        }
    }
    ui->pushButton_13->setChecked(false);
    ui->pushButton_13->setText("Unlock files");
    ui->label_42->setText("Locked");
    event->accept();
}

MainWindow::~MainWindow()
{



    delete ui;
}

