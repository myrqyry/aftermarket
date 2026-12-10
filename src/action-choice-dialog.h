#pragma once
#include <QDialog>
#include <QDialogButtonBox>
#include <QLabel>
#include <QLineEdit>
#include <QMap>
#include <QMessageBox>
#include <QPushButton>
#include <QTreeWidget>
#include <QVBoxLayout>
namespace augment {
struct ActionChoice { QString id, label, group; };
inline QString chooseAction(QWidget *parent, const QString &title, const QList<ActionChoice> &choices,
                            const QString &emptyMessage = "No available actions. Check the OBS plugin and source state.")
{
    if(choices.isEmpty()){
        QMessageBox::information(parent,title,emptyMessage);
        return {};
    }
    QDialog dialog(parent);dialog.setWindowTitle(title);dialog.resize(470,390);
    auto *layout=new QVBoxLayout(&dialog);
    auto *search=new QLineEdit(&dialog);
    search->setObjectName("aftermarket-choice-search");
    search->setPlaceholderText("Search actions…");
    layout->addWidget(search);
    auto *tree=new QTreeWidget(&dialog);
    tree->setObjectName("aftermarket-choice-tree");
    tree->setHeaderHidden(true);
    layout->addWidget(tree,1);
    QMap<QString,QTreeWidgetItem*> groups;
    QMap<QString,int> counts, ordinals;
    for(const auto &c:choices)if(!c.id.isEmpty())++counts[c.group+"\n"+c.label];
    for(const auto &c:choices){
        if(c.id.isEmpty())continue;
        const auto groupName=c.group.isEmpty()?QString("Available actions"):c.group;
        auto *group=groups.value(groupName);
        if(!group){
            group=new QTreeWidgetItem(tree,{groupName});groups[groupName]=group;
            group->setFlags(group->flags()&~Qt::ItemIsSelectable);
        }
        const auto key=c.group+"\n"+c.label;
        const auto label=counts.value(key)>1?c.label+QString(" (%1)").arg(++ordinals[key]):c.label;
        auto *item=new QTreeWidgetItem(group,{label});
        item->setData(0,Qt::UserRole,c.id);
    }
    tree->expandAll();
    auto *hint=new QLabel(&dialog);hint->setWordWrap(true);layout->addWidget(hint);
    auto *buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,&dialog);
    auto *ok=buttons->button(QDialogButtonBox::Ok);ok->setEnabled(false);
    layout->addWidget(buttons);
    auto selection=[tree]{
        auto *item=tree->currentItem();
        if(!item||!item->parent()||item->isHidden()||item->parent()->isHidden())return QString{};
        return item->data(0,Qt::UserRole).toString();
    };
    auto update=[&]{ok->setEnabled(!selection().isEmpty());};
    auto filter=[&](const QString &query){
        int matches=0;
        const auto words=query.simplified().split(' ',Qt::SkipEmptyParts);
        for(int i=0;i<tree->topLevelItemCount();++i){
            auto *group=tree->topLevelItem(i);bool any=false;
            for(int j=0;j<group->childCount();++j){
                auto *item=group->child(j);
                const auto text=item->text(0)+" "+group->text(0);
                bool match=true;
                for(const auto &word:words)match&=text.contains(word,Qt::CaseInsensitive);
                item->setHidden(!match);any|=match;matches+=match;
            }
            group->setHidden(!any);
        }
        if(selection().isEmpty()){tree->clearSelection();tree->setCurrentItem(nullptr);}
        hint->setText(matches?QString("%1 available choices").arg(matches):QString("No matching actions."));
        update();
    };
    QObject::connect(search,&QLineEdit::textChanged,&dialog,filter);
    QObject::connect(tree,&QTreeWidget::currentItemChanged,&dialog,update);
    QObject::connect(buttons,&QDialogButtonBox::accepted,&dialog,[&]{if(!selection().isEmpty())dialog.accept();});
    QObject::connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    QObject::connect(tree,&QTreeWidget::itemDoubleClicked,&dialog,[&]{if(!selection().isEmpty())dialog.accept();});
    filter({});search->setFocus();
    return dialog.exec()==QDialog::Accepted?selection():QString{};
}
}
