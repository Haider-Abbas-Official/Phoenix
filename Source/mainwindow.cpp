#include "mainwindow.h"
#include "ui_mainwindow.h"
//#pragma GCC target("aes,sse4.2")
//#define USE_INTEL_AESNI

#include "AES-Encryption.hpp"
#include "JunkCleaner.hpp"
#include "Utility.hpp"
#include "PathProvide.hpp"
#include "MalwareHashComparison.h"
#include "HeuristicScanner.h"

#include "json.hpp"
//#include "AES.hpp"
//#include "SHA256.h"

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
#include <QStandardPaths>
#include <QNetworkInterface>
#include <QRegularExpression>
#include <QThread>
#include <QtConcurrent>
#include <QMessageBox>

using namespace std;
using nlohmann::json;


//-----------------GLOBAL VARIABLES------------------------

QString AppPath;
QString ProgramFiles;
QString DataFiles;
QString VFolder;
QString QFolder;

string path;
string dpath;
string vfolder;
string MainPassword;

bool SuperSecure = false;
bool UserActive = false;
bool Authorize = false;
bool AdminAccess = false;

QString currentAdapter;
QString currentDNS = "Default";
QString currentSDNS = "Default";


MainWindow::MainWindow(QWidget *parent):QMainWindow(parent),ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    this->setWindowTitle("Phoenix Security");
    setWindowIcon(QIcon(":/phoenix.ico"));
    setFixedSize(1080, 720);

    //-----------------FOLDER AND FILE SETUP------------------------

    ui->stackedWidget->setCurrentWidget(ui->home);
    ui->pushButton_6->click();

    AppPath = QCoreApplication::applicationDirPath();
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


    if(!QFile::exists(ProgramFiles + "/Password.json") && !QFile::exists(ProgramFiles + "/Password.vault")){
        string path = ProgramFiles.toStdString() + "/Password.json";
        fstream file(path,ios::out);
        file<<"[]";
        file.close();
    }
    if(!QFile::exists(ProgramFiles + "/Quarantine.json")){
        string path = ProgramFiles.toStdString() + "/Quarantine.json";
        fstream file(path,ios::out);
        file<<"[]";
        file.close();
    }
    if(!QFile::exists(ProgramFiles + "/Settings.json")){
        string path = ProgramFiles.toStdString() + "/Settings.json";

        ui->pushButton_29->click();
    }
    if(!QFile::exists(ProgramFiles + "/User.json") && !QFile::exists(ProgramFiles + "/User.vault")){
        string path = ProgramFiles.toStdString() + "/User.json";
        fstream file(path,ios::out);
        file.close();
    }
    if(!QFile::exists(ProgramFiles + "/Logs.txt")){
        string path = ProgramFiles.toStdString() + "/Logs.txt";
        fstream file(path,ios::out);
        file.close();
    }


    //-----------------Settings Setup------------------------
    fstream file;
    file.open(path + "/Settings.json",ios::in);
    json j;
    try{
        file>>j;
        if(j["supersecure"] == "true")
            SuperSecure = true;
        if(j["admin-access"] == "true")
            AdminAccess = true;
        if(j["autoask-pass"] == "true")
            ui->stackedWidget->setCurrentWidget(ui->user);
        if(j["autoclear-logs"] == "true"){
            time_t t = time(0);
            tm* now = localtime(&t);
            int day = now->tm_mday;

            if(day % 10  == 0){
                Utility U;
                U.clearlog(path + "/Logs.txt");
            }
        }
        if(j["startup"] == "true"){
            QString exe = QCoreApplication::applicationFilePath();

            string usr = getenv("APPDATA");
            string p1 = usr + "\\Microsoft\\Windows\\Start Menu\\Programs\\Startup\\";

            QString startup = (QString::fromStdString(p1));
            QString shortcut = startup + "/" + "PhoenixSecurity" + ".lnk";

            if (QFile::exists(shortcut) == false)
            {
                QString cmd =
                    "$s=(New-Object -COM WScript.Shell).CreateShortcut('" +
                    shortcut.replace("/", "\\") +
                    "');$s.TargetPath='" +
                    exe.replace("/", "\\") +
                    "';$s.Save()";

                QProcess::execute("powershell", {cmd});

                Utility U;
                U.log("Program Added To Startup",path + "/Logs.txt");
            }

        }
        else if(j["startup"] == "false"){
            string usr = getenv("APPDATA");
            string p1 = usr + "\\Microsoft\\Windows\\Start Menu\\Programs\\Startup\\PhoenixSecurity.lnk";
            if(filesystem::remove(p1) == true){
                Utility U;
                U.log("Program Removed From Startup",path + "/Logs.txt");
            }
        }


    }
    catch (...){};
    file.close();


    //-----------------User Setup------------------------

    if(QFile::exists(ProgramFiles + "/User.vault")){
        UserActive = true;
    }



    //-----------------DNS Interface Setup------------------------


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
            currentAdapter =interface.humanReadableName();
            break;
        }
    }

}

//-----------------Utility Functions------------------------

void MainWindow::ShowPasswordTable()
{
    fstream file(path+"/Password.json",ios::in);
    json arr;

    try
    {
        file>>arr;
        int row = arr.size();

        ui->tableWidget->setRowCount(row+1);
        ui->tableWidget->setColumnCount(2);
        ui->tableWidget->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        ui->tableWidget->verticalHeader()->setDefaultSectionSize(40);

        QFont juraFont("Jura", 14);
        juraFont.setBold(true);

        QTableWidgetItem *Item1 = new QTableWidgetItem("Title");
        Item1->setTextAlignment(Qt::AlignCenter);
        Item1->setFont(juraFont);
        Item1->setBackground(QBrush(QColor("#0d0d0d")));
        ui->tableWidget->setItem(0,0,Item1);

        QTableWidgetItem *Item2 = new QTableWidgetItem("Password");
        Item2->setTextAlignment(Qt::AlignCenter);
        Item2->setFont(juraFont);
        Item2->setBackground(QBrush(QColor("#0d0d0d")));
        ui->tableWidget->setItem(0,1,Item2);

        row=1;
        for(auto j : arr)
        {
            string title = j["title"];
            string password = j["password"];

            QTableWidgetItem *titleItem = new QTableWidgetItem(QString::fromStdString(title));
            QTableWidgetItem *passItem = new QTableWidgetItem(QString::fromStdString(password));

            ui->tableWidget->setItem(row,0,titleItem);
            ui->tableWidget->setItem(row,1,passItem);

            row++;
        }


        file.close();
    }
    catch (...){file.close();}
}

void MainWindow::ShowDNSTable()
{
    fstream file(dpath+"/DNS.json",ios::in);
    json arr;

    try
    {
        file>>arr;
        int row = arr.size();

        ui->tableWidget_2->setRowCount(row+1);
        ui->tableWidget_2->setColumnCount(4);
        ui->tableWidget_2->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        ui->tableWidget_2->verticalHeader()->setDefaultSectionSize(40);

        QFont juraFont("Jura", 14);
        juraFont.setBold(true);

        QTableWidgetItem *Item1 = new QTableWidgetItem("Name");
        Item1->setTextAlignment(Qt::AlignCenter);
        Item1->setFont(juraFont);
        Item1->setBackground(QBrush(QColor("#0d0d0d")));
        ui->tableWidget_2->setItem(0,0,Item1);

        QTableWidgetItem *Item2 = new QTableWidgetItem("Primary");
        Item2->setTextAlignment(Qt::AlignCenter);
        Item2->setFont(juraFont);
        Item2->setBackground(QBrush(QColor("#0d0d0d")));
        ui->tableWidget_2->setItem(0,1,Item2);

        QTableWidgetItem *Item3 = new QTableWidgetItem("Secondary");
        Item3->setTextAlignment(Qt::AlignCenter);
        Item3->setFont(juraFont);
        Item3->setBackground(QBrush(QColor("#0d0d0d")));
        ui->tableWidget_2->setItem(0,2,Item3);

        QTableWidgetItem *Item4 = new QTableWidgetItem("Description");
        Item4->setTextAlignment(Qt::AlignCenter);
        Item4->setFont(juraFont);
        Item4->setBackground(QBrush(QColor("#0d0d0d")));
        ui->tableWidget_2->setItem(0,3,Item4);

        row=1;
        for(auto j : arr)
        {
            string name = j["name"];
            string pri = j["primary"];
            string sec = j["secondary"];
            string des = j["description"];


            QTableWidgetItem *nameItem = new QTableWidgetItem(QString::fromStdString(name));
            QTableWidgetItem *priItem = new QTableWidgetItem(QString::fromStdString(pri));
            QTableWidgetItem *secItem = new QTableWidgetItem(QString::fromStdString(sec));
            QTableWidgetItem *desItem = new QTableWidgetItem(QString::fromStdString(des));

            ui->tableWidget_2->setItem(row,0,nameItem);
            ui->tableWidget_2->setItem(row,1,priItem);
            ui->tableWidget_2->setItem(row,2,secItem);
            ui->tableWidget_2->setItem(row,3,desItem);

            row++;
        }


        file.close();
    }
    catch (...){file.close();}

}


void MainWindow::ShowFiles(QString address)
{
    static QFileSystemModel *model = new QFileSystemModel(this);

    model->setRootPath(address);
    model->setFilter(QDir::Files | QDir::NoDotAndDotDot);

    ui->tableView->setModel(model);
    ui->tableView->setRootIndex(model->index(address));

    ui->tableView->hideColumn(2);
    //ui->tableView->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    ui->tableView->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
    ui->tableView->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Fixed);
    ui->tableView->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Fixed);

    ui->tableView->setColumnWidth(0, 381);
    ui->tableView->setColumnWidth(1, 70);
    ui->tableView->setColumnWidth(3, 150);


}

void MainWindow::ShowQFiles(QString address)
{
    static QFileSystemModel *model = new QFileSystemModel(this);

    model->setRootPath(address);
    model->setFilter(QDir::Files | QDir::NoDotAndDotDot);

    ui->tableView_2->setModel(model);
    ui->tableView_2->setRootIndex(model->index(address));

    ui->tableView_2->hideColumn(2);
    ui->tableView_2->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
    ui->tableView_2->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Fixed);
    ui->tableView_2->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Fixed);

    ui->tableView_2->setColumnWidth(0, 310);
    ui->tableView_2->setColumnWidth(1, 70);
    ui->tableView_2->setColumnWidth(3, 150);


}

void MainWindow::ShowLogs()
{
    ui->textBrowser->clear();

    fstream file(path + "/Logs.txt");
    if(!file.is_open())
        return;

    string l;
    while(getline(file,l))
    {
        ui->textBrowser->append(QString::fromStdString(l));
    }

    file.close();
}


void ENCRYPTFILE(string path,string fname,string password)
{
    QDir originalPath = QDir::current();
    QDir newPath(QString::fromStdString(path));
    QDir::setCurrent(newPath.absolutePath());

    AES A;
    VAULT V;

    V.file_to_vault(fname);
    string f = V.f_v(fname);

    A.add_padding(f);
    A.AES_Encrypt(f,password);


    QDir::setCurrent(originalPath.absolutePath());
}

void DECRYPTFILE(string path,string fname,string password)
{
    QDir originalPath = QDir::current();
    QDir newPath(QString::fromStdString(path));
    QDir::setCurrent(newPath.absolutePath());

    AES A;
    VAULT V;

    A.AES_Decrypt(fname,password);
    A.remove_padding(fname);
    V.vault_to_file(fname);

    QDir::setCurrent(originalPath.absolutePath());
}


void AES_Encrpyt(vector<string> files,string key)
{
    QDir originalPath = QDir::current();
    QDir newPath(VFolder);
    QDir::setCurrent(newPath.absolutePath());


    AES A;
    VAULT V;

    for(int i=0;i<files.size();i++)
    {
        V.file_to_vault(files[i]);
        string f = V.f_v(files[i]);

        A.add_padding(f);
        A.AES_Encrypt(f,key);
    }

    QDir::setCurrent(originalPath.absolutePath());
}

void AES_Decrpyt(vector<string> files,string key)
{
    QDir originalPath = QDir::current();
    QDir newPath(VFolder);
    QDir::setCurrent(newPath.absolutePath());

    AES A;
    VAULT V;

    for(int i=0;i<files.size();i++)
    {
        A.AES_Decrypt(files[i],key);
        A.remove_padding(files[i]);
        V.vault_to_file(files[i]);
    }

    QDir::setCurrent(originalPath.absolutePath());
}


void AES_SuperEncrpyt(vector<string> files,string key)
{
    QDir originalPath = QDir::current();
    QDir newPath(VFolder);
    QDir::setCurrent(newPath.absolutePath());


    AES A;
    SVAULT S;

    for(int i=0;i<files.size();i++)
    {
        string vf = S.file_to_vault(files[i]);

        A.add_padding(vf);
        A.AES_Encrypt(vf,key);
    }

    QDir::setCurrent(originalPath.absolutePath());
}

void AES_SuperDecrypt(vector<string> files,string key)
{
    QDir originalPath = QDir::current();
    QDir newPath(VFolder);
    QDir::setCurrent(newPath.absolutePath());

    AES A;
    SVAULT S;

    for(int i=0;i<files.size();i++)
    {
        A.AES_Decrypt(files[i],key);
        A.remove_padding(files[i]);
        S.vault_to_file(files[i]);
    }

    QDir::setCurrent(originalPath.absolutePath());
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
            int dotPos = f.find_last_of(".");

            if (dotPos != string::npos)
                ext = f.substr(dotPos + 1);

            if(ext == "jpg" || ext == "jpeg" || ext == "png" || ext == "gif" || ext == "webp")
                photos++;
            if(ext == "pdf" || ext == "docx" || ext == "txt" || ext == "pptx" || ext == "xlsx")
                documents++;
        }

        other = total - photos - documents;

        fstream file(path + "/Password.json");
        json arr;
        try
        {
            file>>arr;
            file.close();
        }catch(...){file.close();return;}

        passwords = arr.size();
    }
};


//-----------------BUTTONS------------------------

void MainWindow::on_pushButton_6_clicked()
{ui->stackedWidget->setCurrentWidget(ui->home);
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

    if(Authorize)
    {
        VaultInfo V;
        V.Getinfo();
        ui->label_65->setText(QString::number(V.passwords));
        ui->label_66->setText(QString::number(V.documents));
        ui->label_67->setText(QString::number(V.photos));
        ui->label_68->setText(QString::number(V.other));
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



    ui->label_56->setText(currentAdapter);
    ui->label_57->setText(currentDNS);
    ui->label_63->setText(currentDNS);
    ui->label_64->setText("");
    ShowDNSTable();

}






void MainWindow::on_pushButton_3_clicked()
{
    ui->stackedWidget->setCurrentWidget(ui->settings);

    fstream file(path + "/Settings.json",ios::in);
    json j;

    try {
        file>>j;
        file.close();
    } catch (...){file.close();return;}

    if(j["startup"] == "true")
        ui->pushButton_31->setChecked(true);
    if(j["admin-access"] == "true")
        ui->pushButton_32->setChecked(true);
    if(j["autoask-pass"] == "true")
        ui->pushButton_33->setChecked(true);
    if(j["autoclear-logs"] == "true")
        ui->pushButton_34->setChecked(true);
    if(j["supersecure"] == "true")
        ui->pushButton_37->setChecked(true);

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

    if(QFile::exists(ProgramFiles + "/Password.vault")){
        try{DECRYPTFILE(path,"Password.vault",MainPassword);}
        catch(...)
        {   QFile::remove(ProgramFiles + "/Password.vault");
            ofstream file(path+"/Password.vault");
            file.close();
        }
    }

    ui->stackedWidget->setCurrentWidget(ui->vault_password);
    ShowPasswordTable();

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


void SavePasswords(string title,string password)
{
    fstream file;
    file.open(path+"/Password.json",ios::out|ios::in);
    json arr,j;


    try{file>>arr;}
    catch (...){arr = json::array();}


    j["title"] = title;
    j["password"] = password;

    arr.push_back(j);

    file.close();
    file.open(path+"/Password.json",ios::out|ios::trunc);
    file<<arr.dump(4);
    file.close();
}


void DelPassword(string title)
{
    fstream file;
    file.open(path+"/Password.json",ios::out|ios::in);
    json arr,newarr;

    try
    {
        file>>arr;

        for(auto j : arr)
        {
            if(j["title"] != title)
                newarr.push_back(j);
        }

        file.close();

        file.open(path+"/Password.json",ios::out|ios::trunc);
        file<<newarr.dump(4);
        file.close();
    }
    catch (...){arr = json::array();}
}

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
        SavePasswords(title.toStdString(),password.toStdString());
        ShowPasswordTable();
        ui->lineEdit->clear();
        ui->lineEdit_2->clear();
    }

}

//------EDIT-------
void MainWindow::on_pushButton_15_clicked()
{
    int CRow = ui->tableWidget->currentRow();

    if(CRow != -1 && CRow != 0)
    {
        QString t = ui->tableWidget->item(CRow, 0)->text();
        QString p = ui->tableWidget->item(CRow, 1)->text();

        ui->lineEdit->setText(t);
        ui->lineEdit_2->setText(p);

        DelPassword(t.toStdString());
        ShowPasswordTable();
    }
}


//------DEL-------
void MainWindow::on_pushButton_16_clicked()
{
    int CRow = ui->tableWidget->currentRow();

    if(CRow != -1 && CRow != 0)
    {
        QString t = ui->tableWidget->item(CRow, 0)->text();

        DelPassword(t.toStdString());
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
    int rows = ui->tableView->model()->rowCount(ui->tableView->rootIndex());
    vector<string> files;
    AES A;

    //ENCRYPT
    if(!checked)
    {
        ui->label_42->setText("Encrypted");
        ui->label_55->setText("Your files are safe and secured");

        if(SuperSecure)
        {
            for(int i=0;i<rows;i++)
            {
                string f = FilenamesFromTable(i);

                if(f.find('.') == string::npos)
                    continue;

                try{if(filesystem::file_size(vfolder+ "//" + f) == 0)
                        continue;
                }catch(...){continue;}

                if(f == "temp")
                    continue;

                if(f.substr(f.rfind('.'),f.length()) == ".vault")
                    continue;

                files.push_back(f);
            }

            AES_SuperEncrpyt(files,MainPassword);
        }

        else
        {
            for(int i=0;i<rows;i++)
            {
                string f = FilenamesFromTable(i);

                try{if(filesystem::file_size(vfolder+ "//" + f) == 0)
                        continue;
                }catch(...){continue;}


                if(f.find('.') == string::npos || f.substr(0,f.find('.')) == "temp")
                    continue;

                if(f.substr(f.rfind('.'),f.length()) == ".vault")
                    continue;

                files.push_back(f);
            }

            AES_Encrpyt(files,MainPassword);
        }

    }


    //---------------DECRYPT---------------
    else
    {
        ui->label_42->setText("Decrypted");
        ui->label_55->setText("Your files are available for access");



        if(SuperSecure)
        {
            for(int i=0;i<rows;i++)
            {
                string f = FilenamesFromTable(i);

                if(A.verifyHEADER(vfolder+ "/" + f, MainPassword) == false)
                    continue;

                if(f.find('.') != string::npos)
                    continue;

                if(f == "temp")
                    continue;

                try{if(filesystem::file_size(vfolder+ "/" + f) == 0)
                        continue;
                }catch(...){continue;}

                files.push_back(f);
            }

            AES_SuperDecrypt(files,MainPassword);
        }

        else
        {
            for(int i=0;i<rows;i++)
            {
                string f = FilenamesFromTable(i);

                if(A.verifyHEADER(vfolder+ "/" + f,MainPassword) == false)
                    continue;

                if(f == "temp")
                    continue;

                if(f.find('.') == string::npos)
                    continue;

                try{if(filesystem::file_size(vfolder+ "/" + f) == 0)
                        continue;
                }catch(...){continue;}

                if(f.substr(f.rfind('.'),f.length()) != ".vault")
                    continue;

                files.push_back(f);
            }

            AES_Decrpyt(files,MainPassword);
        }
    }
}



//********************* Settings ****************************

void MainWindow::on_pushButton_30_clicked()
{
    fstream file(path + "/Settings.json",ios::out);
    json j;

    j["startup"] = "false";
    j["admin-access"] = "false";
    j["autoask-pass"] = "false";
    j["autoclear-logs"] = "false";
    j["supersecure"] = "false";
    SuperSecure = false;

    if(ui->pushButton_31->isChecked())
        j["startup"] = "true";
    if(ui->pushButton_32->isChecked())
        j["admin-access"] = "true";
    if(ui->pushButton_33->isChecked())
        j["autoask-pass"] = "true";
    if(ui->pushButton_34->isChecked())
        j["autoclear-logs"] = "true";
    if(ui->pushButton_37->isChecked()){
        j["supersecure"] = "true";
        SuperSecure = true;
    }

    file<<j.dump(4);
    file.close();
}

void MainWindow::on_pushButton_29_clicked()
{
    fstream file(path + "/Settings.json",ios::out);
    json j;

    j["startup"] = "false";
    j["admin-access"] = "false";
    j["autoask-pass"] = "false";
    j["autoclear-logs"] = "false";
    j["supersecure"] = "false";

    file<<j.dump(4);
    file.close();
}


//********************* User Login ****************************


bool PASSWORDCHECK(string path,string fname,string password)
{
    QDir originalPath = QDir::current();
    QDir newPath(QString::fromStdString(path));
    QDir::setCurrent(newPath.absolutePath());

    AES A;
    VAULT V;

    A.AES_Decrypt(fname,password);


    fstream file(fname,ios::binary | ios::in);
    char ch;
    string s = "";

    for(int i=0;i<7;i++)
    {
        file.get(ch);
        s += ch;
    }
    file.close();



    A.AES_Encrypt(fname,password);

    QDir::setCurrent(originalPath.absolutePath());

    if(s == "PHOENIX")
        return true;
    else
        return false;
}


bool USERNAMECHECK(string path,string fname,string password,string username)
{
    QDir originalPath = QDir::current();
    QDir newPath(QString::fromStdString(path));
    QDir::setCurrent(newPath.absolutePath());

    DECRYPTFILE(path,fname,password);

    json J;
    fstream file("User.json",ios::in);
    try{file>>J;}
    catch(...){return false;}
    file.close();

    string usr = J["username"];

    ENCRYPTFILE(path,"User.json",password);

    QDir::setCurrent(originalPath.absolutePath());

    if(usr == username)
        return true;
    else
        return false;
}




void MainWindow::on_pushButton_35_clicked()
{
    string user = ui->lineEdit_3->text().toStdString();
    string pass = ui->lineEdit_4->text().toStdString();

    if(user=="" || pass==""){
        ui->label_43->setText("Invalid Format");
        return;
    }

    if(UserActive == false)
    {
        json j;
        string key = String_To_Hash(pass);

        j["username"] = user;
        j["password"] = pass;

        fstream file(path + "/User.json",ios::in|ios::out);
        file<<j.dump(4);
        file.close();

        ENCRYPTFILE(path,"User.json",pass);

        ui->lineEdit_3->setText("");
        ui->lineEdit_4->setText("");

        Utility U;
        U.log("User Profile Created",path + "/Logs.txt");
        ui->label_44->setText("Profile Created");
        ui->label_43->setText("User Profile has been Created and Secured !\nPlease login to your Profile");
        UserActive = true;
    }

    else if(QFile::exists(ProgramFiles + "/User.vault"))
    {
        string user = ui->lineEdit_3->text().toStdString();
        string pass = ui->lineEdit_4->text().toStdString();

        bool check1 = PASSWORDCHECK(path,"User.vault",pass);

        if(check1)
        {
            bool check2 = USERNAMECHECK(path,"User.vault",pass,user);
            bool check3 = true;

            if(check2)
            {
                Utility U;
                vector<string> VFiles = U.FileIterator(vfolder);

                for(string f : VFiles)
                {
                    if(PASSWORDCHECK(vfolder,f,pass) == false)
                    {
                        check3 = false;
                        break;
                    }
                }


                if(check3){
                    ui->label_44->setText("Authorized");
                    ui->label_43->setText("Access Granted");

                    ui->lineEdit_3->setText("");
                    ui->lineEdit_4->setText("");

                    ui->label_38->setStyleSheet("border-image: url(://GUI/active.png) 0 0 0 0  stretch;");
                    ui->pushButton_4->setStyleSheet("border-image: url(://GUI/user-ON.png) 0 0 0 0 stretch;");
                    Authorize = true;
                    DECRYPTFILE(path,"User.vault",pass);
                    MainPassword = pass;
                }
                else{
                    ui->label_44->setText("Unauthorized");
                    ui->label_43->setText("Error Authenticating Vault Files \n (Make sure there are no Unencrypted files in the vault)");
                }
            }

            else{
                ui->label_44->setText("Unauthorized");
                ui->label_43->setText("Incorrect Username");
            }

        }

        else{
            ui->label_44->setText("Unauthorized");
            ui->label_43->setText("Incorrect Password");
        }


        //ui->label_43->setText(QString::fromStdString("-" + check + "-"));
    }
}



//********************* Junk Cleaner ****************************

JunkCleaner J;

void MainWindow::on_pushButton_17_clicked()
{
    ui->pushButton_17->setEnabled(false);

    for(int i = 0; i <= 30; i++)
    {
        ui->progressBar->setValue(i);
        QCoreApplication::processEvents();
        QThread::msleep(30);
    }

    J.loadPaths(dpath + "/JunkPaths.txt");
    J.loadFiles();
    J.loadSizes();

    for(int i = 30; i <= 100; i++)
    {
        ui->progressBar->setValue(i);
        QCoreApplication::processEvents();
        QThread::msleep(30);
    }

    ui->label_49->setText(QString::fromStdString(J.s1));
    ui->label_50->setText(QString::fromStdString(J.s2));
    ui->label_51->setText(QString::fromStdString(J.s3));
    ui->label_52->setText(QString::fromStdString(J.s4));
    ui->progressBar->setValue(0);
    ui->pushButton_17->setEnabled(true);
}

void MainWindow::on_pushButton_18_clicked()
{
    bool option[4];

    option[0] = ui->pushButton_38->isChecked();
    option[1] = ui->pushButton_39->isChecked();
    option[2] = ui->pushButton_40->isChecked();
    option[3] = ui->pushButton_41->isChecked();

    if(option[0])
        J.deleteFiles(J.F1);
    if(option[1])
        J.deleteFiles(J.F2);
    if(option[2])
        J.deleteFiles(J.F3);
    if(option[3])
        J.deleteFiles(J.F4);

    ui->label_49->setText("");
    ui->label_50->setText("");
    ui->label_51->setText("");
    ui->label_52->setText("");
}



//********************* DNS Changer ****************************

QString setDNS(const QString &adapterName,const QString &dns)
{
    QProcess process;

    QStringList args;

    args << "interface"
         << "ip"
         << "set"
         << "dns"
         << QString("name=\"%1\"").arg(adapterName)
         << "static"
         << dns;

    process.start("netsh", args);

    process.waitForFinished();

    QString output =
        process.readAllStandardOutput();

    QString error =
        process.readAllStandardError();

    if(process.exitCode() == 0){
        Utility U;
        U.log("DNS Changed Successfully",path + "/Logs.txt");
        return "DNS Changed Successfully";
    }


    return "Failed: " + error;
}

QString getDNSInfo(const QString& adapterName)
{
    QProcess process;
    QStringList args;

    args << "interface"
         << "ip"
         << "show"
         << "dns"
         << QString("name=\"%1\"").arg(adapterName);

    process.start("netsh", args);
    process.waitForFinished();

    QString output = process.readAllStandardOutput();

    QRegularExpression ipRegex(
        R"((\d{1,3}\.\d{1,3}\.\d{1,3}\.\d{1,3}))"
        );

    QRegularExpressionMatch match = ipRegex.match(output);

    if (match.hasMatch())
        return match.captured(1);

    return "";
}


//-------------RESTORE DNS-------------
bool setDNSAutomatic(const QString &adapterName)
{
    QProcess process;

    QStringList arguments;

    arguments << "interface"
              << "ip"
              << "set"
              << "dns"
              << QString("name=\"%1\"").arg(adapterName)
              << "dhcp";

    process.start("netsh", arguments);
    process.waitForFinished();

    Utility U;
    U.log("DNS Restored Successfully",path + "/Logs.txt");
    return process.exitCode() == 0;
}




//--------SET DNS BUTTON---------
void MainWindow::on_pushButton_27_clicked()
{
    if(!AdminAccess){
        ui->label_64->setText("Admin Access Required !");
        return;
    }

    ui->pushButton_27->setEnabled(false);
    int CRow = ui->tableWidget_2->currentRow();
    if(CRow == -1){
        ui->pushButton_27->setEnabled(true);
        return;
    }


    QString n = ui->tableWidget_2->item(CRow, 0)->text();
    QString p = ui->tableWidget_2->item(CRow, 1)->text();
    QString s = ui->tableWidget_2->item(CRow, 2)->text();
    QString d = ui->tableWidget_2->item(CRow, 3)->text();


    if(setDNS(currentAdapter, p) == "DNS Changed Successfully"){
        ui->label_64->setText("DND Set ! \n\n" + getDNSInfo(currentAdapter));
        currentDNS = p;
        currentSDNS = s;
        ui->label_57->setText(p);
        ui->label_63->setText(s);
    }
    else
        ui->label_64->setText("Failed to Set DNS");


    ui->pushButton_27->setEnabled(true);
}


//----------RESTORE DNS BUTTON-------------
void MainWindow::on_pushButton_28_clicked()
{
    if(!AdminAccess){
        ui->label_64->setText("Admin Access Required !");
        return;
    }


    if(setDNSAutomatic(currentAdapter) == true){
        ui->label_64->setText("Dns Restored !");
        currentDNS = "Default";
        currentSDNS = "Default";
        ui->label_57->setText("Default");
        ui->label_63->setText("Default");
    }
    else
        ui->label_64->setText("Error Restoring DNS !");
}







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

    QFile::remove(QFolder + "/" + file);
    Utility U;
    U.log("Deleted File From Quarantine",file.toStdString(),path + "/Logs.txt");
}

//---Restore---

void MainWindow::on_pushButton_25_clicked()
{
    QModelIndex index = ui->tableView_2->currentIndex();
    if(!index.isValid())
        return;

    int row = index.row();
    string address="", name = FilenamesFromQTable(row);


    fstream file(path+"/Quarantine.json",ios::in);
    json arr;

    try{
        file>>arr;
    }catch (...){
        ui->label_58->setText("JSON ERROR!");
        return;
    }

    for(auto j : arr)
    {
        if(j["filename"] == name)
        {
            address = j["address"];
            break;
        }
    }

    if(address == ""){
        ui->label_58->setText("Address Not Found!");
        return;
    }

    QString NAME = QString::fromStdString(name);
    QFile::rename(QFolder + "/" + NAME, QString::fromStdString(address));

    Utility U;
    U.log("Restored File From Quarantine",NAME.toStdString(),path + "/Logs.txt");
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

bool dupeCheck(json arr,string address)
{
    for(auto j : arr)
    {
        if(j["address"] == address)
            return true;
    }
    return false;
}


void reportQuarantine(vector<string> fullPath)
{
    json arr,J;
    fstream file(path + "/Quarantine.json",ios::in|ios::out);

    try
    {
        file>>arr;
        file.close();
    }catch (...)
    {
        file.close();
        file.open(path + "/Quarantine.json",ios::out|ios::trunc);
        file<<"[]";
        file.close();
    }

    file.open(path + "/Quarantine.json",ios::in|ios::out|ios::trunc);

    for(auto f : fullPath)
    {
        if(dupeCheck(arr,f))
            continue;


        string fileName = fs::path(f).filename().string();

        J["filename"] = fileName;
        J["address"] = f;

        arr.push_back(J);
    }

    file<<arr.dump(4);
    file.close();
}

void MainWindow::on_pushButton_21_clicked()
{
    QtConcurrent::run([=]()
                      {
                          ui->pushButton_21->setEnabled(false);
                          ui->label_59->setText("");
                          ui->label_60->setText("");
                          ui->label_61->setText("");
                          ui->label_62->setText("");
                          ui->progressBar_2->setValue(0);

                          vector<string> paths;
                          vector<string> files;
                          vector<string> DFILES;
                          vector<string> QFILES;
                          PathProvider P;

                          if(ScanType == "Full")
                              paths = P.getFullScanPaths();
                          else if(ScanType == "Quick")
                              paths = P.getQuickScanPaths();
                          else{ui->pushButton_21->setEnabled(false);return;}


                          JunkCleaner J;
                          ui->label_62->setText("Loading Files");
                          files = J.PathScanner(paths);
                          ui->label_62->setText("");

                          int f = files.size();
                          double singleScore = (1*100.0)/f;
                          double score=0;

                          MalwareHashComparison M;
                          HeuristicScanner H;
                          DetectionResult result;
                          HeuristicResult hresult;
                          M.loadHashes(dpath + "/HashData.txt");


                          for(auto f : files)
                          {
                              result = M.checkHash(f);
                              hresult = H.analyzeFile(f);

                              score = score + singleScore;
                              ui->progressBar_2->setValue(score);


                              if(result.isMalicious == true){
                                  DFILES.push_back(f);
                                  continue;
                              }


                              if(hresult.suspicious == true)
                                  QFILES.push_back(f);

                          }

                          int d = DFILES.size();
                          int q = QFILES.size();

                          //-------Deleting and Moving to Quarantine-------
                          Utility U;
                          U.deleteFiles(DFILES);
                          for(auto f: QFILES)
                          {
                              string fileName = fs::path(f).filename().string();

                              QString old_address = QString::fromStdString(f);
                              QString new_address = QFolder +"/"+ QString::fromStdString(fileName);

                              if(QFile::rename(old_address, new_address))
                                  U.log("File Quarantined",fileName,path + "/Logs.txt");

                          }
                          reportQuarantine(QFILES);

                          for(string f:DFILES){
                              string fileName = fs::path(f).filename().string();
                              U.log("Malicious Hash File Deleted",fileName,path + "/Logs.txt");
                          }


                          ui->progressBar_2->setValue(100);
                          ui->label_59->setText(QString::number(f));
                          ui->label_60->setText(QString::number(d));
                          ui->label_61->setText(QString::number(q));
                          ui->label_62->setText("Scan Completed");
                          ui->pushButton_21->setEnabled(true);
                      });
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

MainWindow::~MainWindow()
{
    if(Authorize)
    {
        ENCRYPTFILE(path,"User.json",MainPassword);
        ENCRYPTFILE(path,"Password.json",MainPassword);

        if(ui->pushButton_13->isChecked()){
            ShowFiles(VFolder);
            ui->pushButton_13->click();
        }
    }

    if(AdminAccess && (currentDNS!="Default"))
        setDNSAutomatic(currentAdapter);


    delete ui;
}

