#include "appearance.h"
#include <QApplication>
#include <QStyle>
#include <QPalette>

void applyAppearance(bool light)
{
    const QString bg=light?"#f4f5fa":"#0c0f17", surface=light?"#ffffff":"#191e2a";
    const QString ink=light?"#22243d":"#f0f0fc", line=light?"#d7daea":"#343954";
    const QString tint=light?"#e4dcff":"#272e3d", accent=light?"#743cc1":"#cdd6e4";
    QPalette palette=qApp->style()->standardPalette();
    palette.setColor(QPalette::Window,QColor(bg)); palette.setColor(QPalette::WindowText,QColor(ink));
    palette.setColor(QPalette::Text,QColor(ink)); palette.setColor(QPalette::Base,QColor(surface));
    palette.setColor(QPalette::AlternateBase,QColor(light?"#f2f2f9":"#191d30"));
    palette.setColor(QPalette::Button,QColor(surface)); palette.setColor(QPalette::ButtonText,QColor(ink));
    palette.setColor(QPalette::Highlight,QColor("#9470cc")); palette.setColor(QPalette::HighlightedText,Qt::white);
    qApp->setPalette(palette);
    qApp->setStyleSheet(QString(R"(
    QWidget {font:14px "Segoe UI";color:%1;}
    QMainWindow,QStackedWidget,QDialog {background:%2;}
    QFrame#sidebar {background:%3;border:1px solid %4;}
    QFrame[objectName^="card"] {background:transparent;border:0;}
    QLabel {background:transparent;}
    QLabel#brand {font-size:23px;font-weight:800;color:%1;}
    QFrame[objectName^="cardTool"],QFrame#metric,QFrame#choice,QFrame#cleanupRow {background:%3;border:1px solid %4;border-radius:9px;}
    QLabel#heroCaption {font-size:12px;font-weight:650;color:%5;} QLabel[objectName^="toolStatus"] {background:%6;border-radius:10px;padding:3px 8px;font-size:12px;} QLabel[objectName^="statusBadge"] {background:#19332f;color:#86d7af;padding:3px 9px;border-radius:9px;font-size:12px;} QLabel#moduleTag {color:#d87a53;font-size:12px;font-weight:700;}
    QFrame#choice QPushButton,QFrame#cleanupRow QPushButton {border-radius:6px;}
    QLabel#brandSub {font-size:13px;color:%5;padding-left:48px;padding-bottom:14px;}
    QLabel[objectName^="heading"] {font-size:32px;font-weight:700;padding:2px 0 4px;}
    QPushButton {padding:8px 16px;min-height:20px;border-radius:7px;border:1px solid %4;background:%3;}
    QFrame#sidebar QPushButton {border:0;text-align:left;background:transparent;padding:9px 12px;}
    QPushButton:hover,QFrame#sidebar QPushButton:hover {background:%6;color:%1;}
    QPushButton:checked,QFrame#sidebar QPushButton:checked {background:%6;color:%5;font-weight:650;}
    QFrame#sidebar QPushButton:checked {color:#ed8052;}
    QPushButton:pressed,QFrame#sidebar QPushButton:pressed {background:#795997;color:white;}
    QPushButton:focus,QComboBox:focus,QLineEdit:focus {border:1px solid %5;}
    QPushButton:disabled {color:#898998;}
    QPushButton#pushButton,QPushButton#pushButton_18,QPushButton#pushButton_21,QPushButton#pushButton_27,QPushButton#pushButton_30,QPushButton#pushButton_35 {background:#ff723f;color:#251c29;font-weight:700;}
    QPushButton#pushButton:hover,QPushButton#pushButton_21:hover,QPushButton#pushButton_27:hover,QPushButton#pushButton_30:hover,QPushButton#pushButton_35:hover {background:#ffd09e;}
    QPushButton#pushButton:pressed,QPushButton#pushButton_21:pressed,QPushButton#pushButton_27:pressed,QPushButton#pushButton_30:pressed,QPushButton#pushButton_35:pressed {background:#e89070;}
    QLineEdit,QComboBox {background:%3;border:1px solid %4;border-radius:15px;padding:8px 14px;}
    QListView#adapterOptions {background:%3;color:%1;border:1px solid %4;selection-background-color:%6;selection-color:%1;outline:0;}
    QListView#adapterOptions::item {background:%3;color:%1;padding:7px 12px;}
    QListView#adapterOptions::item:selected,QListView#adapterOptions::item:hover {background:%6;color:%1;}
    QTableView,QTextBrowser {background:%3;border:0;selection-background-color:%6;selection-color:%1;}
    QHeaderView,QTableCornerButton::section,QHeaderView::section {background:%3;color:%5;border:0;}
    QHeaderView::section {padding:9px 10px;border-bottom:1px solid %4;font-weight:600;}
    QTableView::item {padding:4px 7px;}
    QProgressBar {border:0;background:%3;text-align:center;border-radius:8px;}
    QProgressBar::chunk {background:#be8ae1;border-radius:7px;}
    )").arg(ink,bg,surface,line,accent,tint));
}

#include <QIcon>
#include <QPainter>
#include <QPainterPath>
QIcon navigationIcon(int index)
{
    QIcon icon;
    for (auto mode : {QIcon::Off,QIcon::On}) {
        QPixmap image(48,48);
        image.fill(Qt::transparent);
        QPainter p(&image); p.scale(2,2); p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(mode==QIcon::On ? QColor("#ff8350") : QColor("#9aa7b9"),1.8,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
        if (index==0) {
            for (int x : {3,13}) for (int y : {3,13}) p.drawRoundedRect(x,y,7,7,1.5,1.5);
        } else if (index==1) {
            QPainterPath path; path.moveTo(12,2); path.lineTo(20,5); path.lineTo(20,11);
            path.quadTo(20,17,12,22); path.quadTo(4,17,4,11); path.lineTo(4,5); path.closeSubpath(); p.drawPath(path);
        } else if (index==2) {
            p.drawRoundedRect(4,10,16,11,2,2); p.drawArc(7,2,10,13,0,180*16); p.drawLine(12,14,12,17);
        } else if (index==3) {
            p.drawLine(17,2,12,10); p.drawPolygon(QPolygonF{{6,9},{15,13},{12,21},{2,17}});
        } else {
            p.drawLine(12,7,12,12); p.drawLine(5,12,19,12); p.drawLine(5,12,5,16); p.drawLine(19,12,19,16);
            p.drawRoundedRect(8,2,8,5,1,1); p.drawRoundedRect(2,16,6,5,1,1); p.drawRoundedRect(16,16,6,5,1,1);
        }
        p.end(); icon.addPixmap(image,QIcon::Normal,mode);
    }
    return icon;
}
