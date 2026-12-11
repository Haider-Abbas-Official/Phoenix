#include "illustrations.h"
#include "reference_layout.h"
#include <QtWidgets>
#include <cmath>

namespace {
enum class Art { Phoenix, Radar, Vault, Network, Layers, Lock, Sliders, Profile, Log, Quarantine };
const QColor gold("#ffdcad");

void facet(QPainter &p,QPolygonF points,QColor color)
{
    p.setPen(QPen(QColor(45,18,11,75),.65));
    p.setBrush(color);
    p.drawPolygon(points);
}

// The wings are built from overlapping folded feathers. The same geometry is
// used for the large dashboard illustration and the small brand mark.
void phoenix(QPainter &p)
{
    p.save();
    for (int side : {-1,1}) {
        p.save(); p.scale(side,1);
        facet(p,{{4,4},{31,-17},{91,-66},{68,-20},{27,18}},QColor("#e45f26"));
        facet(p,{{16,2},{91,-66},{70,-34}},gold);
        facet(p,{{24,8},{74,-30},{52,0}},QColor("#ff9f52"));
        facet(p,{{16,12},{62,-9},{38,18},{15,24}},QColor("#d85c2f"));
        facet(p,{{13,15},{43,10},{24,32},{6,36}},QColor("#ff9846"));
        facet(p,{{5,17},{27,23},{16,43},{6,34}},QColor("#a24226"));
        p.restore();
    }
    facet(p,{{-17,0},{-2,-16},{8,0},{7,26},{-3,43}},QColor("#ffab52"));
    facet(p,{{-12,15},{-2,28},{-13,58},{-21,67}},QColor("#f87830"));
    facet(p,{{-2,21},{8,21},{2,55},{-9,72}},QColor("#ffc170"));
    facet(p,{{5,21},{15,16},{12,40},{5,58}},QColor("#d75625"));
    facet(p,{{-8,0},{-6,-24},{5,-39},{20,-36},{26,-25},{13,-26},{7,-16},{7,14}},QColor("#ffbd69"));
    facet(p,{{-6,-24},{-10,-44},{5,-39}},QColor("#e46a31"));
    facet(p,{{5,-39},{20,-36},{12,-32}},QColor("#fff1bd"));
    facet(p,{{16,-33},{26,-25},{17,-27}},QColor("#ad4826"));
    p.restore();
}

void illustration(QPainter &p,Art art)
{
    p.save();
    p.setPen(QPen(gold,2.4,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    const QColor face = art==Art::Vault || art==Art::Lock ? QColor("#896cdb") : QColor("#388a9e");
    const QColor dark = art==Art::Vault || art==Art::Lock ? QColor("#312752") : QColor("#16374e");
    const QColor top = art==Art::Vault || art==Art::Lock ? QColor("#e9cfff") : QColor("#a9f4ec");
    if (art==Art::Phoenix) phoenix(p);
    else if (art==Art::Radar) {
        QPainterPath shield;shield.moveTo(0,-48);shield.cubicTo(12,-40,29,-36,38,-35);
        shield.lineTo(36,0);shield.cubicTo(34,22,15,38,0,48);shield.cubicTo(-16,38,-34,22,-36,0);shield.lineTo(-38,-35);shield.closeSubpath();
        QLinearGradient metal(-35,-45,35,40);metal.setColorAt(0,QColor("#befff1"));metal.setColorAt(.5,QColor("#46bda9"));metal.setColorAt(1,QColor("#155266"));
        p.setBrush(metal);p.setPen(QPen(QColor("#bdfff4"),2));p.drawPath(shield);
        p.setPen(QPen(QColor("#163944"),7,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));p.drawPolyline(QPolygonF{{-15,0},{-4,11},{18,-13}});
    } else if (art==Art::Network) {
        p.setBrush(dark); p.drawEllipse(QPointF(),40,40); p.setBrush(Qt::NoBrush);
        p.drawEllipse(QPointF(),18,40); p.drawEllipse(QPointF(),40,14);
        for(auto pt : {QPoint(-62,-34),QPoint(65,-29),QPoint(57,38),QPoint(-57,35)}) {
            p.drawLine(QPointF(pt)*.65,pt); p.setBrush(gold); p.drawEllipse(pt,4,4); p.setBrush(Qt::NoBrush);
        }
    } else if (art==Art::Vault || art==Art::Quarantine) {
        facet(p,{{-47,-31},{-22,-46},{45,-35},{20,-19}},top);
        facet(p,{{20,-19},{45,-35},{45,27},{20,45}},face);
        facet(p,{{-47,-31},{20,-19},{20,45},{-47,33}},dark);
        p.save(); p.translate(-14,5); p.shear(0,.16); p.setPen(QPen(gold,2)); p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(-25,-24,50,49,4,4);
        if(art==Art::Vault) {
            p.drawEllipse(QPoint(),13,13); for(int i=0;i<3;++i){p.drawLine(0,0,0,-12);p.rotate(120);}
        } else { p.drawPolygon(QPolygon{{0,-16},{16,13},{-16,13}}); p.drawLine(0,-5,0,3); p.drawPoint(0,8); }
        p.restore();
    } else if (art==Art::Layers || art==Art::Log) {
        for (int y : {23,6,-11}) {
            facet(p,{{-47.,double(y)},{0.,y-22.},{48.,double(y)},{1.,y+24.}},y==-11?top:face);
            facet(p,{{-47.,double(y)},{1.,y+24.},{1.,y+30.},{-47.,y+6.}},dark);
        }
        if(art==Art::Log){ p.setPen(QPen(face,2)); for(int j=0;j<3;j++)p.drawLine(-16+j*6,-12+j*3,4+j*6,-21+j*3); }
        else {p.setPen(QPen(gold,2));p.drawLine(43,-39,43,-24);p.drawLine(36,-32,50,-32);}
    } else if(art==Art::Lock) {
        p.setPen(QPen(top,7));p.drawArc(-23,-42,46,62,0,180*16);
        p.setBrush(face);p.setPen(QPen(gold,2));p.drawRoundedRect(-34,-12,68,50,6,6);
        p.setBrush(gold);p.drawEllipse(QPointF(0,7),5,5);p.drawLine(0,11,0,21);
    } else if(art==Art::Sliders) {
        for(int j=0;j<3;j++){int y=-25+j*25; p.setPen(QPen(face,7));p.drawLine(-45,y,45,y);
            p.setPen(QPen(top,2));p.drawLine(-45,y,45,y);p.setBrush(dark);p.drawEllipse(QPoint(-23+(j*27)%60,y),8,8);}
    } else {
        p.setBrush(dark);p.drawRoundedRect(-44,-35,88,70,7,7);p.setBrush(face);
        p.drawEllipse(QPoint(-13,-9),10,10);p.drawArc(-31,5,36,28,0,180*16);
        for(int y : {-13,-3,7})p.drawLine(8,y,31,y);
    }
    p.restore();
}

// Paint the large symbols on a transparent surface so they work on both themes.
QPixmap moduleArtwork(const QString &name)
{
    if(name!="phoenix" && name!="radar" && name!="vault")
        return QPixmap(":/GUI/ref-"+name+".png");
    QPixmap image(600,600);
    image.fill(Qt::transparent);
    QPainter p(&image);
    p.setRenderHint(QPainter::Antialiasing);
    p.translate(300,300);
    p.scale(3,3);
    if(name=="phoenix"){
        p.setPen(QPen(QColor("#637184"),1.5));
        p.drawPolygon(QPolygonF{{0,-84},{65,-46},{65,43},{0,82},{-65,43},{-65,-46}});
        phoenix(p);
    }else if(name=="radar"){
        p.setPen(QPen(QColor("#567784"),2));
        p.setBrush(QColor("#182832"));
        p.drawEllipse(QPointF(),85,85);
        p.setBrush(Qt::NoBrush);
        for(int radius:{21,42,63,80})p.drawEllipse(QPointF(),radius,radius);
        p.drawLine(-94,0,94,0);p.drawLine(0,-94,0,94);
        QConicalGradient sweep(QPointF(),48);
        sweep.setColorAt(0,QColor(255,119,64,160));
        sweep.setColorAt(.18,QColor(255,119,64,0));
        sweep.setColorAt(1,Qt::transparent);
        p.setBrush(sweep);p.setPen(Qt::NoPen);p.drawPie(-79,-79,158,158,48*16,65*16);
        p.setPen(QPen(QColor("#ff8758"),3));p.drawLine(0,0,53,-59);
        p.setPen(Qt::NoPen);p.setBrush(QColor("#ff8758"));p.drawEllipse(QPointF(38,36),4,4);
        p.setBrush(QColor("#64c5c1"));p.drawEllipse(QPointF(-36,-42),4,4);
    }else{
        p.setPen(QPen(QColor("#94a4b6"),12,Qt::SolidLine,Qt::RoundCap));
        QPainterPath shackle;shackle.moveTo(-50,-15);shackle.lineTo(-50,-43);
        shackle.cubicTo(-50,-92,16,-92,16,-43);shackle.lineTo(16,-15);p.drawPath(shackle);
        p.setPen(Qt::NoPen);p.setBrush(QColor("#94a4b6"));p.drawRoundedRect(-69,-20,104,84,10,10);
        p.setBrush(QColor("#192331"));p.drawEllipse(QPointF(-18,9),10,10);p.drawRoundedRect(-23,10,10,22,3,3);
        p.setBrush(QColor("#fb7843"));p.drawPolygon(QPolygonF{{50,28},{61,37},{14,85},{0,85},{0,72}});
        p.drawEllipse(QPointF(54,26),23,23);p.setBrush(QColor("#192331"));p.drawEllipse(QPointF(59,20),6,6);
    }
    return image;
}

class AspectImage final : public QLabel {
protected:
    void paintEvent(QPaintEvent*) override {
        auto image=pixmap();
        if(image.isNull()) return;
        QSize target=image.size().scaled(size(),Qt::KeepAspectRatio);
        QRect area(QPoint(),target);
        area.moveCenter(rect().center());
        QPainter painter(this);
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        painter.drawPixmap(area,image);
    }
};

class Banner final : public QWidget {
    Art art;
    bool large;
    bool thumbnail;
public:
    Banner(Art symbol,bool hero,QWidget *parent=nullptr,bool tile=false) : QWidget(parent),art(symbol),large(hero),thumbnail(tile) {
        setMinimumHeight(tile?46:(hero?165:84));
        setMaximumHeight(tile?76:(hero?300:132));
        setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Preferred);
    }
    QSize sizeHint() const override { return {thumbnail?125:350,thumbnail?100:(large?230:108)}; }
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
        const QRectF box(rect());
        const qreal w=width(), h=height();
        const QColor base=palette().color(QPalette::Window);
        const bool light=base.lightness()>145;
        const QColor hues[]={QColor("#fd9163"),QColor("#71e3cd"),QColor("#a493ff"),QColor("#ffb382"),
            QColor("#67dbf1"),QColor("#70a8ff"),QColor("#d293ff"),QColor("#af9bff"),QColor("#ff9db8"),QColor("#73ded4")};
        const QColor hue=hues[int(art)];
        const QPointF center(w*(thumbnail?.5:.79),h*.49);
        const QString name=large?"phoenix":art==Art::Radar?"radar":art==Art::Vault?"vault":art==Art::Layers?"cleaner":art==Art::Network?"dns":art==Art::Lock?"vault":art==Art::Quarantine?"radar":"";
        if(name.isEmpty() && !large){
            const QString asset=art==Art::Sliders?"settings":art==Art::Profile?"profile":"logs";
            QPixmap glyph(":/GUI/rail-"+asset+".png");p.setRenderHint(QPainter::SmoothPixmapTransform);
            const qreal side=qMin(h*.58,76.);p.drawPixmap(QRectF(w*.8-side/2,(h-side)/2,side,side),glyph,glyph.rect());return;
        }
        if (!name.isEmpty()) {
            if(large){
                p.setBrush(palette().color(QPalette::Base));p.setPen(QPen(light?QColor("#d7dce7"):QColor("#343b4a")));
                p.drawRoundedRect(box.adjusted(.5,.5,-.5,-.5),12,12);
            }
            const QPixmap icon=moduleArtwork(name);
            const qreal limit=thumbnail?64:(large?h*.74:h*.83);
            QSizeF size=icon.size();size.scale(qMin(w*(thumbnail?.7:.34),limit*1.24),limit,Qt::KeepAspectRatio);
            QPointF origin(thumbnail?0:w-size.width()-w*.065,(h-size.height())/2);
            p.setRenderHint(QPainter::SmoothPixmapTransform);
            p.drawPixmap(QRectF(origin,size),icon,icon.rect());
            return;
        }
        QPainterPath flow;flow.addEllipse(center,w*.20,h*.48);
        QRadialGradient atmosphere(center,w*(thumbnail?.49:.44));
        QColor mist=hue;mist.setAlpha(light?60:70);atmosphere.setColorAt(0,mist);atmosphere.setColorAt(1,Qt::transparent);
        p.fillPath(flow,atmosphere);
        // Smooth flowing contours span the space around the module emblem.
        for(int j=0;j<14;j++){
            qreal t=j/13.0;
            QPainterPath wave;wave.moveTo(-w*.08,h*(.69+.21*t));
            wave.cubicTo(w*.26,h*(1.25-.4*t),w*.39,h*(.38-.41*t),w*.62,h*(.51-.38*t));
            wave.cubicTo(w*.79,h*(.65+.11*t),w*.86,h*(-.3+.72*t),w*1.1,h*(.34+.25*t));
            QColor c=QColor::fromHsv((hue.hsvHue()+int(t*48))%360,145,light?163:244,thumbnail?75:65);
            p.setPen(QPen(c,.9));p.setBrush(Qt::NoBrush);p.drawPath(wave);
        }
        p.translate(center);qreal scale=qMin(h/(thumbnail?127.:139.),w/(thumbnail?150.:530.));p.scale(scale,scale);
        QRadialGradient orb(-17,-23,78);orb.setColorAt(0,hue.lighter(138));orb.setColorAt(.34,hue.darker(128));
        orb.setColorAt(.8,hue.darker(325));orb.setColorAt(1,hue.darker(190));
        p.setBrush(orb);p.setPen(QPen(hue.lighter(130),.9));p.drawEllipse(QPointF(),51,51);
        p.save();p.rotate(-24);p.setBrush(Qt::NoBrush);p.setPen(QPen(hue,1.3));p.drawArc(QRectF(-76,-25,152,50),180*16,182*16);p.restore();
        p.scale(.62,.62);illustration(p,art);
    }
};

QPixmap stamp(Art art,int size) {
    QPixmap pix(size*3,size*3);pix.fill(Qt::transparent);
    QPainter p(&pix);p.setRenderHint(QPainter::Antialiasing);
    p.translate(pix.width()/2.,pix.height()/2.);qreal s=pix.width()/(art==Art::Phoenix?188.:130.);p.scale(s,s);illustration(p,art);
    p.end();pix.setDevicePixelRatio(3);return pix;
}

QLabel *title(const QString &s,int size,QWidget *parent=nullptr){
    auto l=new QLabel(s,parent);l->setStyleSheet(QString("color:#fff3e5;background:transparent;font-size:%1px;font-weight:700;").arg(size));return l;
}

void emptyLayout(QLayout *layout){
    while(auto item=layout->takeAt(0)){
        if(item->layout()){emptyLayout(item->layout());}
        delete item;
    }
}
}

void installIllustrations(QWidget *window)
{
    auto pages=window->findChild<QStackedWidget*>("stackedWidget");
    auto brand=window->findChild<QLabel*>("brand");
    auto brandRow=new QHBoxLayout;auto mark=new QLabel;mark->setPixmap(QPixmap(":/GUI/rail-brand.png").scaledToWidth(46,Qt::SmoothTransformation));brandRow->addWidget(mark);brandRow->addWidget(brand);brandRow->addStretch();
    auto rail=qobject_cast<QVBoxLayout*>(brand->parentWidget()->layout());rail->insertLayout(0,brandRow);
    window->findChild<QLabel*>("brandSub")->setText("Security suite");
    const QVector<Art> symbols={Art::Phoenix,Art::Radar,Art::Quarantine,Art::Vault,Art::Lock,Art::Lock,Art::Layers,Art::Network,Art::Sliders,Art::Log,Art::Profile};
    for(int i=0;i<pages->count();++i){
        auto page=pages->widget(i);auto layout=qobject_cast<QVBoxLayout*>(page->layout());
        auto heading=page->findChildren<QLabel*>(QRegularExpression("^heading")).first();
        auto banner=new Banner(symbols.value(i,Art::Phoenix),i==0,page);
        auto copy=new QVBoxLayout(banner);copy->setContentsMargins(i?0:27,8,8,8);copy->setSpacing(6);if(!i)copy->addStretch();else copy->addSpacing(12);
        if(i){
            QString kicker,description;
            if(i==1){kicker="01  /  ANTIVIRUS";description="On-demand malware scanning";}
            if(i==3){kicker="02  /  VAULT";description="Encrypted credentials and personal files";}
            if(i==6){kicker="03  /  STORAGE";description="Analyze local caches and reclaim disk space";}
            if(i==7){kicker="04  /  NETWORK";description="Configure IPv4 name resolution";}
            kicker.replace("  /  "," • ");
            if(!kicker.isEmpty()){auto tag=new QLabel(kicker);tag->setObjectName("moduleTag");copy->addWidget(tag);}
            auto pageTitle=new QLabel(heading->text());pageTitle->setStyleSheet("background:transparent;font-size:32px;font-weight:700;");auto titleRow=new QHBoxLayout;titleRow->addWidget(pageTitle);if(!kicker.isEmpty()){auto state=new QLabel(i==1?"On demand":i==3?"Profile required":i==6?"Local storage":"IPv4");state->setFixedHeight(23);state->setObjectName("statusBadge"+QString::number(i));titleRow->addWidget(state);titleRow->addStretch();}copy->addLayout(titleRow);if(!description.isEmpty())copy->addWidget(new QLabel(description));copy->addStretch();layout->removeWidget(heading);heading->hide();layout->insertWidget(0,banner);
            layout->setSpacing(9);
            if (page->objectName()=="settings" || page->objectName()=="user" || page->objectName()=="anti" || page->objectName()=="clean" || page->objectName()=="vault") {
                banner->setMaximumHeight(216);layout->setStretch(0,2);
            }
            if(i==1 || i==3 || i==6) {
                emptyLayout(layout);
                for(auto card:page->findChildren<QFrame*>(QRegularExpression("^card")))card->hide();
                layout->setContentsMargins(18,10,18,16);layout->setSpacing(12);
                banner->setMaximumHeight(320);layout->addWidget(banner,2);
                auto button=[&](int id){auto b=page->findChild<QPushButton*>("pushButton_"+QString::number(id));b->show();return b;};
                auto label=[&](int id){auto l=page->findChild<QLabel*>("label_"+QString::number(id));l->show();return l;};
                auto section=[&](QString text){auto l=new QLabel(text);l->setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Fixed);l->setStyleSheet("font-size:17px;font-weight:650;");layout->addWidget(l);};
                auto metrics=[&](QStringList names,int first){
                    auto row=new QHBoxLayout;
                    for(int j=0;j<names.size();j++){auto card=new QFrame;card->setObjectName("metric");auto col=new QVBoxLayout(card);col->setContentsMargins(15,12,15,12);auto value=label(first+j);value->setStyleSheet("font-size:25px;font-weight:650;");auto caption=new QLabel(names[j]);auto captionRow=new QHBoxLayout;auto glyph=new QLabel;glyph->setPixmap(page->style()->standardIcon(j==0?QStyle::SP_FileIcon:j==1?QStyle::SP_FileDialogDetailedView:j==2?QStyle::SP_DirIcon:QStyle::SP_DriveHDIcon).pixmap(16,16));captionRow->addWidget(glyph);captionRow->addWidget(caption);captionRow->addStretch();col->addLayout(captionRow);col->addWidget(value);row->addWidget(card);}
                    layout->addLayout(row);
                };
                if(i==1 || i==3){
                    section(i==1?"Scan locations":"");
                    auto choices=new QHBoxLayout;
                    for(int j=0;j<2;j++){
                        auto card=new QFrame;card->setObjectName("choice");auto col=new QVBoxLayout(card);
                        auto b=button(i==1?(j?19:20):(j?11:10));
                        b->setIcon(page->style()->standardIcon(i==1?(j?QStyle::SP_DriveHDIcon:QStyle::SP_FileDialogContentsView):(j?QStyle::SP_DirIcon:QStyle::SP_FileIcon)));
                        b->setMinimumHeight(42);b->setStyleSheet("text-align:left;font-size:17px;font-weight:600;padding-left:16px;");
                        if(i==3){
                            auto head=new QHBoxLayout;auto name=new QLabel(j?"Personal files":"Saved credentials");name->setStyleSheet("font-size:16px;font-weight:600;");head->addWidget(name);head->addStretch();b->setMinimumHeight(24);b->setStyleSheet("padding:3px 9px;font-size:13px;");head->addWidget(b);col->addLayout(head);
                            auto meter=new QProgressBar;meter->setObjectName(j?"volumeMeter":"accessMeter");meter->setRange(0,100);meter->setValue(0);meter->setTextVisible(false);meter->setFixedHeight(6);col->addWidget(meter);
                            auto detail=new QLabel;detail->setObjectName(j?"volumeInfo":"accessInfo");col->addWidget(detail);
                        }else{
                            b->setStyleSheet("background:transparent;border:0;text-align:left;font-weight:650;font-size:18px;padding:0;");
                            col->addWidget(b);auto detail=new QLabel(j?"Scan all configured locations":"Scan frequently targeted locations");col->addWidget(detail);
                        }
                        choices->addWidget(card);
                    }
                    layout->addLayout(choices);
                    if(i==1){label(62)->setText("On-demand scanner ready");auto actions=new QHBoxLayout;actions->addWidget(button(21));actions->addWidget(button(22));layout->addLayout(actions);layout->addWidget(label(62));}
                    else {auto message=new QHBoxLayout;message->addWidget(label(53));message->addWidget(label(54));layout->addLayout(message);}
                    
                    if(i==1)metrics({"Scanned","Skipped or failed","Quarantined"},59);
                    else { metrics({"Passwords","Documents","Photos","Other files"},65);auto links=new QHBoxLayout;for(auto entry:{qMakePair(QString("Lock vault"),4),qMakePair(QString("Add new item"),10)}){auto link=new QPushButton(entry.first);links->addWidget(link);if(entry.second==4){link->setObjectName("lockSession");continue;}QObject::connect(link,&QPushButton::clicked,window->findChild<QPushButton*>("pushButton_"+QString::number(entry.second)),&QPushButton::click);}layout->addLayout(links); }
                } else {
                    section("Cleanup categories");
                    auto grid=new QGridLayout;grid->setHorizontalSpacing(18);grid->setVerticalSpacing(6);
                    for(int j=0;j<4;j++){
                        auto card=new QFrame;card->setObjectName("cleanupRow");auto col=new QHBoxLayout(card);col->setContentsMargins(8,2,15,2);auto b=button(38+j);b->setMinimumHeight(22);
                        b->setStyleSheet("text-align:left;font-weight:600;padding-left:12px;");
                        auto toggle=new QToolButton;toggle->setAccessibleName(b->text());toggle->setStyleSheet("border:0;background:transparent;");toggle->setFixedSize(36,24);QObject::connect(toggle,&QToolButton::clicked,b,&QPushButton::click);auto mark=[toggle](bool checked){QPixmap pm(68,44);pm.fill(Qt::transparent);QPainter p(&pm);p.setRenderHint(QPainter::Antialiasing);p.scale(2,2);p.setPen(Qt::NoPen);p.setBrush(checked?QColor("#8b7bb9"):QColor("#50596c"));p.drawRoundedRect(1,4,31,15,7,7);p.setBrush(Qt::white);p.drawEllipse(QPointF(checked?24:9,11.5),5.5,5.5);p.end();pm.setDevicePixelRatio(2);toggle->setIcon(QIcon(pm));toggle->setIconSize(QSize(34,22));};
                        mark(b->isChecked());QObject::connect(b,&QPushButton::toggled,b,mark);
                        col->addWidget(b,1);col->addWidget(label(49+j));col->addWidget(toggle);grid->addWidget(card,j,0);
                    }
                    layout->addLayout(grid);
                    auto bar=page->findChild<QProgressBar*>();bar->setFixedHeight(12);bar->setTextVisible(false);layout->addWidget(bar);
                    auto actions=new QHBoxLayout;actions->addWidget(button(17));actions->addWidget(button(18));layout->addLayout(actions);
                }
                continue;
            }
            if(page->objectName()=="vault_files" || page->objectName()=="vault_password"){
                const bool files=page->objectName()=="vault_files";
                layout->setContentsMargins(32,18,32,18);
                layout->setSpacing(12);
                banner->setFixedHeight(100);
                pageTitle->setStyleSheet("font-size:36px;font-weight:650;");
                auto table=page->findChild<QTableView*>();
                table->verticalHeader()->hide();
                table->verticalHeader()->setDefaultSectionSize(42);
                table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft|Qt::AlignVCenter);
                table->horizontalHeader()->setHighlightSections(false);
                table->horizontalHeader()->setFixedHeight(42);
                table->setSelectionBehavior(QAbstractItemView::SelectRows);
                table->setSelectionMode(QAbstractItemView::SingleSelection);
                table->setEditTriggers(QAbstractItemView::NoEditTriggers);
                table->setShowGrid(false);
                table->setWordWrap(false);
                table->setAlternatingRowColors(true);
                table->setStyleSheet("QTableView{border:1px solid #394457;border-radius:8px;font-size:16px;} QHeaderView::section{padding:6px 12px;font-size:15px;} QTableView::item{padding:5px 12px;}");
                auto section=new QLabel(files?"Stored files":"Saved credentials");
                section->setStyleSheet("font-size:18px;font-weight:600;");
                layout->insertWidget(layout->indexOf(table),section);
                layout->setStretch(layout->indexOf(table),1);
                auto status=page->findChild<QLabel*>(files?"label_55":"label_15");
                status->setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Maximum);
                for(auto action:page->findChildren<QPushButton*>()){
                    action->setStyleSheet("font-size:16px;padding:8px 16px;border-radius:8px;");
                }
                if(!files){
                    auto save=page->findChild<QPushButton*>("pushButton_14");
                    save->setStyleSheet("QPushButton{background:#ff743f;color:#221a18;font-size:16px;font-weight:600;padding:8px 20px;} QPushButton:hover{background:#ffa075;} QPushButton:pressed{background:#e46535;}");
                }
            }
            if(i==7){
                auto card=page->findChild<QFrame*>("card81");
                auto group=qobject_cast<QVBoxLayout*>(card->layout());
                emptyLayout(group);
                auto row=new QHBoxLayout;
                const QStringList captions={"Network adapter · IPv4","Primary","Secondary"};
                QList<QWidget*> fields={page->findChild<QComboBox*>("adapterPicker"),page->findChild<QLabel*>("label_57"),page->findChild<QLabel*>("label_63")};
                for(auto old:card->findChildren<QLabel*>(QRegularExpression("^caption")))old->hide();
                for(int j=0;j<3;++j){auto column=new QVBoxLayout;column->addWidget(new QLabel(captions[j]));column->addWidget(fields[j]);row->addLayout(column,j==0?3:2);}
                group->addLayout(row);
            }
            for(auto card:page->findChildren<QFrame*>(QRegularExpression("^card"))) {
                auto group=qobject_cast<QVBoxLayout*>(card->layout());
                if (!group || !group->count()) continue;
                auto first=qobject_cast<QLabel*>(group->itemAt(0)->widget());
                if (!first || first->text().isEmpty()) continue;
                auto row=new QHBoxLayout;auto badge=new QLabel;
                badge->setPixmap(stamp(symbols.value(i),28));row->addWidget(badge);
                group->removeWidget(first);row->addWidget(first);row->addStretch();group->insertLayout(0,row);
            }
            if (page->objectName()=="settings" || page->objectName()=="clean") {
                for (auto b:page->findChildren<QPushButton*>()) if (b->isCheckable()) {
                    QIcon state;
                    for (bool on:{false,true}) {
                        QPixmap pm(84,48);pm.fill(Qt::transparent);
                        QPainter brush(&pm);brush.setRenderHint(QPainter::Antialiasing);brush.scale(2,2);
                        brush.setBrush(on?QColor("#71559d"):QColor("#676a83"));brush.setPen(Qt::NoPen);
                        brush.drawRoundedRect(1,3,38,19,9,9);brush.setBrush(on?QColor("#f2dfff"):QColor("#f0eeed"));
                        brush.drawEllipse(QPointF(on?29:11,12.5),6.5,6.5);brush.end();
                        state.addPixmap(pm,QIcon::Normal,on?QIcon::On:QIcon::Off);
                    }
                    b->setIcon(state);b->setIconSize(QSize(36,21));b->setStyleSheet("text-align:left;padding:8px 14px;");
                }
            }
            continue;
        }
        auto scan=page->findChild<QPushButton*>("pushButton");
        auto profile=page->findChild<QPushButton*>("pushButton_4");
        auto settings=page->findChild<QPushButton*>("pushButton_3");
        auto logs=page->findChild<QPushButton*>("pushButton_2");
        emptyLayout(layout);
        for(auto card:page->findChildren<QFrame*>(QRegularExpression("^card")))card->hide();
        layout->setSpacing(12);heading->hide();
        auto eyebrow=new QLabel("SYSTEM STATUS  •  ON-DEMAND SCANNING");eyebrow->setObjectName("heroCaption");copy->addWidget(eyebrow);
        auto dashboard=new QLabel("Dashboard");dashboard->setStyleSheet("font-size:44px;font-weight:650;background:transparent;");copy->addWidget(dashboard);
        auto caption=new QLabel("Inspect files for known signatures\nand suspicious behavior.");caption->setStyleSheet("background:transparent;font-size:15px;");copy->addWidget(caption);
        scan->setText("Open antivirus scanner  →");copy->addWidget(scan,0,Qt::AlignLeft);copy->addStretch();
        layout->addWidget(banner,3);
        auto tools=new QHBoxLayout;tools->setSpacing(18);
        
        const QStringList actions={"Open vault","Analyze storage","Manage DNS"};
        const QStringList targets={"pushButton_8","pushButton_7","pushButton_9"};
        const QVector<Art> art={Art::Vault,Art::Layers,Art::Network};
        for(int j=0;j<3;j++){
            auto tile=new QFrame;tile->setObjectName("cardTool"+QString::number(j));
            auto stack=new QVBoxLayout(tile);stack->setContentsMargins(26,22,26,24);stack->setSpacing(10);
            auto image=new Banner(art[j],false,tile,true);stack->addWidget(image);
            auto tileTitle=new QLabel(QStringList{"Vault","Junk cleaner","DNS settings"}[j]);tileTitle->setStyleSheet("font-size:21px;font-weight:650;");stack->addWidget(tileTitle);
            auto description=new QLabel(QStringList{"Secure your passwords, documents, and personal files.","Analyze temporary files and caches to free up disk space.","Choose DNS providers and manage your adapter’s IPv4 configuration."}[j]);description->setWordWrap(true);stack->addWidget(description);stack->addStretch();
            auto chip=new QLabel(QStringList{"Profile required","Ready to analyze","IPv4 adapters"}[j]);chip->setObjectName("toolStatus"+QString::number(j));stack->addWidget(chip,0,Qt::AlignLeft);
            
            auto button=new QPushButton(actions[j]+"  →");button->setStyleSheet("font-size:16px;font-weight:600;padding:7px 16px;");stack->addWidget(button);tools->addWidget(tile);
            QObject::connect(button,&QPushButton::clicked,window->findChild<QPushButton*>(targets[j]),&QPushButton::click);
        }
        layout->addLayout(tools,3);
        auto utility=new QHBoxLayout;utility->setSpacing(16);
        const QStringList footIcons={"profile","settings","logs"};int foot=0;
        for(auto b:{profile,settings,logs}){b->setIcon(QIcon(":/GUI/rail-"+footIcons[foot++]+".png"));utility->addWidget(b);b->show();}
        layout->addLayout(utility);scan->show();
    }
    // Rectangles measured in the two supplied reference images.
    ReferenceLayout::apply(window->findChild<QFrame*>("sidebar"),{219,791},{{16,15,188,40},{22,48,178,27},{14,98,191,42},{14,151,191,42},{14,204,191,42},{14,257,191,42},{14,310,191,42},{0,355,1,1},{14,642,191,42},{14,689,191,42},{14,735,191,42}});
    ReferenceLayout::apply(pages->widget(0),{1029,791},{{24,22,983,299},{24,345,983,340},{24,728,983,44}});
    {
        auto page=pages->widget(1);
        auto old=page->layout();
        emptyLayout(old);delete old;
        for(auto child:page->findChildren<QWidget*>(QString(),Qt::FindDirectChildrenOnly))child->hide();
        QList<QWidget*> widgets;
        QList<QRectF> positions;
        auto place=[&](QWidget *w,QRectF r){w->setParent(page);w->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);w->show();widgets<<w;positions<<r;};
        auto text=[&](QString t,int size,QRectF r,bool bold=false){
            auto l=new QLabel(t);l->setStyleSheet(QString("background:transparent;font-size:%1px;font-weight:%2;").arg(size).arg(bold?650:400));place(l,r);return l;
        };
        auto icon=[&](QString n,QRectF r){auto l=new AspectImage;l->setPixmap(n=="radar"?moduleArtwork(n):QPixmap(":/GUI/av-"+n+".png"));l->setScaledContents(true);place(l,r);};
        auto btn=[&](int id){return page->findChild<QPushButton*>("pushButton_"+QString::number(id));};
        auto frame=[&](QRectF r){auto f=new QFrame;f->setObjectName("metric");place(f,r);};
        text("01 · ANTIVIRUS",21,{38,29,230,32},true)->setStyleSheet("color:#e27f54;font-size:21px;font-weight:650;");
        text("Antivirus",43,{38,63,205,58},true);
        auto badge=text("● Ready",16,{244,78,96,36});badge->setAlignment(Qt::AlignCenter);badge->setStyleSheet("background:#15302c;color:#78ceab;border-radius:16px;font-size:16px;");
        text("On-demand system scanning",18,{38,121,580,38});
        icon("radar",{749,18,223,222});
        text("Scan locations",19,{38,211,260,37},true);
        for(int j=0;j<2;j++){
            int x=38+j*529;auto mode=btn(j?19:20);mode->setIcon(QIcon());mode->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);mode->setText("");mode->setAccessibleName(j?"Full scan":"Quick scan");mode->setStyleSheet("QPushButton{border:1px solid #394352;border-radius:12px;} QPushButton:checked{border-color:#607487;}");place(mode,{double(x),258,508,87});
            auto glyph=new QLabel;QPixmap pix(84,90);pix.fill(Qt::transparent);
            QPainter pen(&pix);pen.setRenderHint(QPainter::Antialiasing);pen.scale(2,2);
            pen.setPen(QPen(QColor(j?"#83c8b2":"#ffac80"),2.2,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
            if(j){QPainterPath path;path.moveTo(21,5);path.lineTo(35,10);path.quadTo(36,32,21,40);path.quadTo(6,32,7,10);path.closeSubpath();pen.drawPath(path);pen.drawPolyline(QPolygonF{{14,23},{19,28},{28,18}});}
            else{pen.drawEllipse(QRectF(6,11,30,30));pen.drawLine(21,11,21,5);pen.drawLine(17,5,25,5);pen.drawLine(21,25,27,18);}
            pen.end();glyph->setPixmap(pix);glyph->setScaledContents(true);place(glyph,{x+20.,278,42,45});
            text(j?"Full scan":"Quick scan",20,{x+74.,270,365,36},true);
            text(j?"Check all configured scan locations":"Check frequently targeted locations",15,{x+74.,301,390,32});
            for(int k=0;k<3;k++)widgets[widgets.size()-1-k]->setAttribute(Qt::WA_TransparentForMouseEvents);
        }
        auto start=btn(21);start->setText("Start scan");start->setIcon(page->style()->standardIcon(QStyle::SP_MediaPlay));start->setIconSize({20,20});place(start,{38,371,508,47});place(btn(22),{567,371,508,47});
        QStringList captions={"Files scanned","Files skipped / failed","Quarantined"};
        for(int j=0;j<3;j++){
            int x=38+j*353;frame({double(x),450,332,109});icon(QStringList{"file","skip","lock"}[j],{x+18.,465,25,28});
            text(captions[j],16,{x+52.,460,260,38});
            auto value=page->findChild<QLabel*>("label_"+QString::number(59+j));value->setText("0");value->setStyleSheet("background:transparent;font-size:29px;font-weight:650;");place(value,{x+19.,495,180,47});
            if(j)icon(j==1?"ok":"done",{x+276.,504,36,36});
        }
        auto status=page->findChild<QLabel*>("label_62");status->clear();place(status,{38,568,1000,36});
        auto progress=new QProgressBar;progress->setObjectName("scanProgress");place(progress,{38,615,810,16});progress->hide();
        auto cancel=new QPushButton("Cancel scan");cancel->setObjectName("cancelScan");place(cancel,{865,604,210,40});cancel->hide();
        auto reference=new ReferenceLayout({1108,716},positions);page->setLayout(reference);
        for(auto w:widgets)reference->addWidget(w);
    }
    {
        auto page=pages->widget(3);
        auto add=page->findChildren<QPushButton*>();
        auto addItem=*std::find_if(add.begin(),add.end(),[](QPushButton* b){return b->text()=="Add new item";});
        auto old=page->layout();emptyLayout(old);delete old;
        for(auto w:page->findChildren<QWidget*>(QString(),Qt::FindDirectChildrenOnly))w->hide();
        QList<QWidget*> widgets;QList<QRectF> bounds;
        auto place=[&](QWidget* w,QRectF r){
            w->setParent(page);w->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
            w->show();widgets<<w;bounds<<r;
        };
        auto label=[&](QString text,QString style,QRectF r){
            auto w=new QLabel(text);w->setStyleSheet(style);place(w,r);return w;
        };
        auto art=[&](QString name,QRectF r){
            auto w=new AspectImage;w->setPixmap(name=="hero"?moduleArtwork("vault"):QPixmap(":/GUI/vault-"+name+".png"));w->setScaledContents(true);place(w,r);
        };
        auto panel=[&](QRectF r){auto f=new QFrame;f->setObjectName("metric");place(f,r);};
        const QString muted="font-size:17px;color:#96a5b5;";
        label("02 · VAULT","font-size:21px;font-weight:650;color:#ef8052;",{38,28,250,36});
        label("Vault","font-size:43px;font-weight:650;",{38,63,125,64});
        auto badge=page->findChild<QLabel*>("statusBadge3");
        badge->setFixedHeight(36);badge->setAlignment(Qt::AlignCenter);
        badge->setStyleSheet("background:#18332e;color:#7fd2ad;border:0;border-radius:18px;font-size:17px;");
        place(badge,{164,81,180,38});
        label("Profile-protected credentials and files",muted,{38,127,730,38});
        art("hero",{804,44,165,183});
        for(int i=0;i<2;++i){
            double x=38+i*529;
            panel({x,260,509,149});art(i?"folder":"key",{x+19,281,43,42});
            label(i?"Personal files":"Saved credentials","font-size:19px;font-weight:600;",{x+69,278,235,48});
            auto action=page->findChild<QPushButton*>(i?"pushButton_11":"pushButton_10");
            action->setIcon(QIcon(i?":/GUI/vault-folder.png":":/GUI/vault-key.png"));action->setIconSize({19,19});
            action->setStyleSheet("font-size:16px;font-weight:600;padding:3px 6px;border-radius:7px;");
            place(action,{x+(i?336:266),281,i?151.:221.,43});
            auto bar=page->findChild<QProgressBar*>(i?"volumeMeter":"accessMeter");
            bar->setFixedHeight(10);bar->setStyleSheet(QString("QProgressBar{background:#303b49;border-radius:5px;}QProgressBar::chunk{background:%1;border-radius:5px;}").arg(i?"#7976d6":"#40ae88"));
            place(bar,{x+21,343,466,10});
            auto detail=page->findChild<QLabel*>(i?"volumeInfo":"accessInfo");
            detail->setStyleSheet(muted);place(detail,{x+21,357,463,40});
        }
        for(int i=0;i<4;++i){
            double x=38+i*264.5;
            panel({x,430,244,126});
            art(QStringList{"lock","doc","photo","file"}[i],{x+18,447,34,36});
            label(QStringList{"Passwords","Documents","Photos","Other"}[i],"font-size:19px;font-weight:600;",{x+60,442,180,46});
            auto value=page->findChild<QLabel*>("label_"+QString::number(65+i));
            value->setStyleSheet("font-size:29px;font-weight:600;");place(value,{x+20,485,213,54});
        }
        auto lock=page->findChild<QPushButton*>("lockSession");
        for(auto b:{lock,addItem})b->setStyleSheet("font-size:18px;border-radius:10px;");
        place(lock,{38,590,509,49});place(addItem,{567,590,509,49});
        label("Credential encryption · Windows Data Protection",muted,{38,651,1020,42});
        place(page->findChild<QLabel*>("label_53"),{38,211,155,35});
        place(page->findChild<QLabel*>("label_54"),{198,211,850,35});
        auto layout=new ReferenceLayout({1108,716},bounds);page->setLayout(layout);
        for(auto w:widgets) layout->addWidget(w);
    }
    {
        auto page=pages->widget(6);
        auto old=page->layout(); emptyLayout(old); delete old;
        for(auto w:page->findChildren<QWidget*>(QString(),Qt::FindDirectChildrenOnly)) w->hide();
        QList<QWidget*> widgets; QList<QRectF> bounds;
        auto place=[&](QWidget *w,QRectF r){
            w->setParent(page);w->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
            w->show();widgets<<w;bounds<<r;
        };
        auto label=[&](QString name,QString text,QString style,QRectF r){
            auto w=new QLabel(text);w->setObjectName(name);w->setStyleSheet(style);place(w,r);return w;
        };
        auto art=[&](QString name,QRectF r){
            auto image=new AspectImage;image->setPixmap(QPixmap(":/GUI/clean-"+name+".png"));
            image->setScaledContents(true);image->setAttribute(Qt::WA_TransparentForMouseEvents);place(image,r);
        };
        const QString muted="font-size:17px;color:#94a4b5;";
        label("","03 · JUNK CLEANER","font-size:21px;font-weight:650;color:#ef8052;",{38,28,320,36});
        label("","Junk cleaner","font-size:43px;font-weight:650;",{38,63,274,64});
        label("cleanBadge","●  Ready to analyse","background:#392923;color:#ffac70;border:1px solid #795039;border-radius:17px;font-size:16px;",{312,81,210,37})->setAlignment(Qt::AlignCenter);
        label("cleanSub","Storage optimizer",muted,{38,127,720,38});
        art("disk",{776,39,187,182});
        label("","Scanned items","font-size:19px;font-weight:650;",{38,210,340,39});
        for(int i=0;i<4;++i){
            double y=258+i*65;
            auto b=page->findChild<QPushButton*>("pushButton_"+QString::number(38+i));
            b->setStyleSheet("QPushButton{text-align:left;padding-left:86px;border-radius:11px;font-size:18px;font-weight:600;} QPushButton:checked{background:palette(button);color:palette(text);}");
            place(b,{38,y,1038,54});
            auto mark=label("","","background:#ff723f;color:#161c24;border-radius:4px;font-size:16px;font-weight:700;",{58,y+16,21,21});
            mark->setAlignment(Qt::AlignCenter);
            auto sync=[mark](bool checked){mark->setText(checked?"✓":"");mark->setStyleSheet(checked?"background:#ff723f;color:#161c24;border-radius:4px;font-size:16px;font-weight:700;":"border:1px solid #8895a5;border-radius:4px;");};
            sync(b->isChecked());QObject::connect(b,&QPushButton::toggled,b,sync);
            art(QStringList{"folder","web","media","app"}[i],{91,y+13,28,28});
            auto bar=new QProgressBar;bar->setObjectName("cleanShare"+QString::number(i));
            bar->setTextVisible(false);bar->setValue(0);bar->setStyleSheet("QProgressBar{background:#303d4c;border-radius:5px;}QProgressBar::chunk{background:#ab7550;border-radius:5px;}");
            place(bar,{565,y+22,354,10});
            auto pct=label("cleanPercent"+QString::number(i),"—",muted,{931,y,50,54});
            auto size=page->findChild<QLabel*>("label_"+QString::number(49+i));size->setAlignment(Qt::AlignRight|Qt::AlignVCenter);
            size->setStyleSheet("font-size:17px;font-weight:600;");place(size,{978,y,78,54});
            for(QWidget* w:QList<QWidget*>{mark,size,pct,bar})w->setAttribute(Qt::WA_TransparentForMouseEvents);
        }
        label("cleanSummary","Analyse files to calculate the selected size.","background:palette(button);border:1px solid #384557;border-radius:10px;padding-left:15px;font-size:17px;",{38,522,1038,47});
        auto progress=page->findChild<QProgressBar*>("progressBar");place(progress,{38,573,1038,8});progress->hide();
        for(int i=0;i<2;++i){
            auto b=page->findChild<QPushButton*>("pushButton_"+QString::number(17+i));b->setStyleSheet("font-size:18px;border-radius:10px;");
            if(!i)b->setText("Analyse files");
            place(b,{38.+529*i,590,509,48});
        }
        label("cleanFooter","Choose the categories to include in cleanup.",muted,{38,650,1038,43});
        auto layout=new ReferenceLayout({1108,716},bounds);page->setLayout(layout);
        for(auto w:widgets)layout->addWidget(w);
    }
    {
        auto page=window->findChild<QWidget*>("settings");
        auto old=page->layout();emptyLayout(old);delete old;
        for(auto w:page->findChildren<QWidget*>(QString(),Qt::FindDirectChildrenOnly))w->hide();
        QList<QWidget*> widgets;
        QList<QRectF> bounds;
        auto place=[&](QWidget* w,QRectF rect){
            w->setParent(page);w->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
            w->show();widgets<<w;bounds<<rect;
        };
        auto tag=new QLabel("05 · SETTINGS");tag->setStyleSheet("font-size:21px;font-weight:650;color:#ef8052;");
        place(tag,{38,28,320,36});
        auto title=new QLabel("Settings");title->setStyleSheet("font-size:43px;font-weight:650;");
        place(title,{38,60,420,64});
        QPixmap gear(192,192);gear.fill(Qt::transparent);
        QPainter painter(&gear);painter.setRenderHint(QPainter::Antialiasing);
        painter.translate(96,96);painter.setPen(QPen(QColor("#91a2b5"),10,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
        QPolygonF outline;
        for(int tooth=0;tooth<8;++tooth){
            for(auto point:QList<QPointF>{{-22.5,65},{-13,65},{-9,84},{9,84},{13,65}}){
                qreal a=qDegreesToRadians(tooth*45.+point.x());
                outline<<QPointF(point.y()*std::sin(a),-point.y()*std::cos(a));
            }
        }
        painter.drawPolygon(outline);painter.drawEllipse(QPointF(0,0),26,26);painter.end();
        auto graphic=new AspectImage;graphic->setPixmap(gear);graphic->setScaledContents(true);place(graphic,{817,65,96,96});
        int row=0;
        for(int id:{31,32,33,34,37}){
            auto b=page->findChild<QPushButton*>("pushButton_"+QString::number(id));
            QIcon toggle;
            for(bool on:{false,true}){
                QPixmap image(80,44);image.fill(Qt::transparent);QPainter p(&image);
                p.setRenderHint(QPainter::Antialiasing);p.setPen(Qt::NoPen);
                p.setBrush(on?QColor("#c65d30"):QColor("#384555"));p.drawRoundedRect(1,2,78,40,20,20);
                p.setBrush(on?QColor("#fff2dd"):QColor("#b8c5d2"));p.drawEllipse(on?44:6,7,30,30);p.end();
                toggle.addPixmap(image,QIcon::Normal,on?QIcon::On:QIcon::Off);
            }
            b->setIcon(toggle);b->setIconSize({40,22});
            b->setStyleSheet("QPushButton{text-align:left;padding-left:18px;font-size:17px;border-radius:10px;} QPushButton:checked{background:palette(button);color:palette(text);}");
            place(b,{38,221.+57.5*row++,1038,50});
        }
        for(int id:{29,30,42}){
            auto b=page->findChild<QPushButton*>("pushButton_"+QString::number(id));
            b->setStyleSheet("font-size:17px;border-radius:10px;");
            place(b,id==42?QRectF(38,641,1038,47):QRectF(id==29?38:567,524,509,48));
        }
        auto layout=new ReferenceLayout({1108,716},bounds);page->setLayout(layout);
        for(auto w:widgets)layout->addWidget(w);
    }
    {
        auto page=window->findChild<QWidget*>("user");
        auto old=page->layout();
        emptyLayout(old);
        delete old;
        for(auto w:page->findChildren<QWidget*>(QString(),Qt::FindDirectChildrenOnly)) w->hide();

        auto tag=new QLabel("06 · PROFILE");
        tag->setStyleSheet("font-size:21px;font-weight:650;color:#ef8052;");
        auto heading=new QLabel("Profile");
        heading->setStyleSheet("font-size:43px;font-weight:650;");
        auto avatar=new AspectImage;
        QPixmap art(192,192);
        art.fill(Qt::transparent);
        QPainter painter(&art);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.scale(2,2);
        painter.setPen(QPen(QColor("#91a2b5"),4,Qt::SolidLine,Qt::RoundCap));
        painter.drawEllipse(QRectF(33,9,30,30));
        QPainterPath shoulders;
        shoulders.moveTo(15,82);
        shoulders.cubicTo(15,41,81,41,81,82);
        painter.drawPath(shoulders);
        painter.end();
        avatar->setPixmap(art);
        avatar->setScaledContents(true);
        auto card=new QFrame;
        card->setStyleSheet("background:palette(button);border:1px solid #384455;border-radius:14px;");
        auto idIcon=new QLabel;
        QPixmap idArt(60,48);idArt.fill(Qt::transparent);
        QPainter idPainter(&idArt);idPainter.scale(2,2);idPainter.setRenderHint(QPainter::Antialiasing);
        idPainter.setPen(QPen(QColor("#99aabc"),1.6,Qt::SolidLine,Qt::RoundCap));
        idPainter.drawRoundedRect(2,3,26,18,2,2);idPainter.drawEllipse(QRectF(7,7,4,4));
        idPainter.drawArc(QRectF(5,13,9,7),0,180*16);idPainter.drawLine(17,9,24,9);idPainter.drawLine(17,13,22,13);
        idPainter.end();idIcon->setPixmap(idArt);idIcon->setScaledContents(true);
        auto section=new QLabel("Unlock your vault");
        section->setStyleSheet("font-size:21px;font-weight:600;");
        auto username=page->findChild<QLineEdit*>("lineEdit_3");
        auto password=page->findChild<QLineEdit*>("lineEdit_4");
        auto submit=page->findChild<QPushButton*>("pushButton_35");
        username->addAction(QIcon(art),QLineEdit::LeadingPosition);
        password->addAction(QIcon(":/GUI/vault-lock.png"),QLineEdit::LeadingPosition);
        for(auto field:{username,password})field->setStyleSheet("font-size:17px;border-radius:10px;background:palette(window);padding-left:8px;");
        submit->setStyleSheet("font-size:17px;border-radius:10px;");
        QObject::connect(username,&QLineEdit::returnPressed,password,[password]{password->setFocus();});
        QObject::connect(password,&QLineEdit::returnPressed,submit,&QPushButton::click);
        auto layout=new ReferenceLayout({1108,716},{{38,28,320,36},{38,60,420,64},{817,65,96,96},
            {38,221,1038,308},{69,255,30,24},{111,244,640,46},{69,308,976,51},{69,380,976,51},{69,451,976,47},
            {38,540,1038,42},{38,584,1038,56}});
        page->setLayout(layout);
        QList<QWidget*> controls={tag,heading,avatar,card,idIcon,section,username,password,submit,
            page->findChild<QLabel*>("label_43"),page->findChild<QLabel*>("label_44")};
        for(auto control:controls){layout->addWidget(control);control->show();control->raise();}
    }
    auto dns=pages->widget(7);
    auto old=dns->layout();
    emptyLayout(old);
    delete old;
    for(auto child:dns->findChildren<QWidget*>(QString(),Qt::FindDirectChildrenOnly)) child->hide();
    QList<QWidget*> controls;
    QList<QRectF> bounds;
    auto place=[&](QWidget* w,QRectF rect){
        w->setParent(dns);
        w->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
        controls<<w; bounds<<rect; w->show();
    };
    auto caption=[&](QString value,QString style,QRectF rect){
        auto label=new QLabel(value);
        label->setStyleSheet(style);
        place(label,rect);
        return label;
    };
    const QString muted="font-size:17px;color:#929fb1;background:transparent;";
    caption("04 · DNS SETTINGS","font-size:21px;font-weight:650;color:#ed8052;",{38,29,310,36});
    caption("DNS settings","font-size:43px;font-weight:650;",{38,63,282,64});
    auto badge=caption("●  IPv4","font-size:16px;color:#76cda8;background:#16312e;border-radius:17px;",{321,81,96,36});
    badge->setObjectName("dnsResolverBadge");
    badge->setAlignment(Qt::AlignCenter);
    caption("Manage DNS resolution for the selected adapter",muted,{38,126,700,40});
    auto globe=new AspectImage;
    QPixmap globeArt(380,432);
    globeArt.fill(Qt::transparent);
    QPainter painter(&globeArt);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.scale(2,2);
    painter.translate(95,108);
    QPolygonF ring{{0,-95},{81,-48},{81,48},{0,95},{-81,48},{-81,-48}};
    painter.setPen(QPen(QColor("#364353"),4));
    painter.drawPolygon(ring);
    for(auto point:ring) painter.drawLine(point,point*.62);
    painter.setBrush(QColor("#91a2b5"));
    painter.setPen(Qt::NoPen);
    for(auto point:ring) painter.drawEllipse(point,11,11);
    painter.setPen(QPen(QColor("#91a2b5"),4));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(QRectF(-53,-55,106,110));
    painter.drawEllipse(QRectF(-27,-55,54,110));
    painter.drawLine(0,-54,0,54);
    painter.drawLine(-52,0,52,0);
    for(int sign:{-1,1}){
        QPainterPath parallel;
        parallel.moveTo(-40,sign*36);
        parallel.quadTo(0,sign*10,40,sign*36);
        painter.drawPath(parallel);
    }
    painter.end();
    globe->setPixmap(globeArt);
    globe->setScaledContents(true);
    place(globe,{775,30,190,216});
    caption("Network adapter · IPv4",muted,{38,181,352,38});
    auto picker=dns->findChild<QComboBox*>("adapterPicker");auto popupStyle=QStyleFactory::create("Fusion");popupStyle->setParent(picker);picker->setStyle(popupStyle);picker->setView(new QListView(picker));picker->view()->setObjectName("adapterOptions");picker->setStyleSheet("QComboBox{combobox-popup:0;padding-right:32px;}QComboBox::drop-down{width:28px;border:0;}QComboBox::down-arrow{image:url(:/GUI/drop-arrow.png);width:12px;height:7px;}");place(picker,{38,220,350,41});
    for(int n=0;n<2;++n){
        const double x=n?575:413;
        caption(n?"Secondary":"Primary",muted,{x,193,161,32});
        auto value=dns->findChild<QLabel*>(n?"label_63":"label_57");
        value->setStyleSheet("font-size:20px;font-weight:600;");
        place(value,{x,222,160,40});
    }
    auto table=dns->findChild<QTableWidget*>("tableWidget_2");
    table->setStyleSheet("QTableWidget{font-size:16px;border:1px solid #384352;border-radius:10px;} QTableWidget::item{padding:0 8px;border-bottom:1px solid #354050;} QHeaderView::section{font-size:16px;padding:4px 8px;}");
    table->setAlternatingRowColors(false);
    table->setStyleSheet(table->styleSheet()+" QTableWidget{background:palette(window);selection-background-color:#294641;}");
    dns->setStyleSheet(R"(
        QComboBox {font-size:17px;border-radius:8px;}
        QPushButton {font-size:17px;font-weight:600;border:1px solid #69788b;border-radius:10px;background:palette(button);color:palette(button-text);}
        QPushButton:hover {background:#37475b;color:white;}
        QPushButton:pressed {background:#293546;color:white;}
        QPushButton#pushButton_27 {background:#ff743f;border-color:#dc6638;color:#201811;}
        QPushButton#pushButton_27:hover {background:#ff9665;}
        QPushButton#pushButton_27:pressed {background:#e36634;}
        QPushButton:disabled,QPushButton#pushButton_27:disabled {background:#394454;border-color:#596778;color:#d3dae3;}
        QPushButton:focus {border:2px solid #879fc4;}
    )");
    table->horizontalHeader()->setFixedHeight(40);
    place(table,{38,282,1038,285});
    place(dns->findChild<QPushButton*>("pushButton_27"),{38,589,509,49});
    place(dns->findChild<QPushButton*>("pushButton_28"),{567,589,509,49});
    auto footer=dns->findChild<QLabel*>("label_64");
    footer->setStyleSheet(muted);
    place(footer,{38,648,1038,48});
    auto layout=new ReferenceLayout({1108,716},bounds);
    dns->setLayout(layout);
    for(auto control:controls) layout->addWidget(control);
}
