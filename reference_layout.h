#pragma once
#include <QLayout>
#include <QWidget>

// Reference coordinates are relative to the content pane (the rail and
// native window frame are outside it). Qt controls retain input and focus.
class ReferenceLayout final : public QLayout
{
    QList<QLayoutItem*> items;
    QList<QRectF> bounds;
    QSizeF design;
public:
    ReferenceLayout(QSizeF size,QList<QRectF> rectangles)
        :bounds(std::move(rectangles)),design(size) {}
    ~ReferenceLayout() override { while(!items.isEmpty()) delete items.takeLast(); }
    void addItem(QLayoutItem *item) override {items.append(item);}
    int count() const override {return items.size();}
    QLayoutItem *itemAt(int index) const override {return items.value(index);}
    QLayoutItem *takeAt(int index) override {return index>=0 && index<count()?items.takeAt(index):nullptr;}
    QSize sizeHint() const override {return design.toSize();}
    QSize minimumSize() const override {return {};}
    void setGeometry(const QRect &area) override {
        QLayout::setGeometry(area);
        const qreal sx=area.width()/design.width(), sy=area.height()/design.height();
        for(int i=0;i<qMin(items.size(),bounds.size());++i){
            auto r=bounds[i];
            items[i]->setGeometry(QRect(area.x()+qRound(r.x()*sx),area.y()+qRound(r.y()*sy),
                                       qRound(r.width()*sx),qRound(r.height()*sy)));
        }
    }
    static void apply(QWidget *page,QSizeF size,QList<QRectF> rectangles){
        auto old=page->layout();
        if(!old || old->count()!=rectangles.size())return;
        auto next=new ReferenceLayout(size,std::move(rectangles));
        while(auto item=old->takeAt(0)){
            if(auto child=item->layout()) child->setParent(next);
            next->addItem(item);
        }
        delete old;
        page->setLayout(next);
    }
};
