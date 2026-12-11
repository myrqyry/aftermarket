#pragma once
#include "plugin-diagnostics.h"
#include "health-resources.h"
#include "historical-diagnostics.h"
#include <QDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QCheckBox>
#include <QPushButton>
#include <QTableWidget>
#include <QHeaderView>
#include <QScrollBar>
#include <QTimer>
#include <QElapsedTimer>
#include <QShowEvent>
#include <QHideEvent>
#include <QClipboard>
#include <QApplication>
#include <QMessageBox>
#include <QSignalBlocker>
#include <QPointer>
#include <functional>

namespace augment {
class DiagnosticsDashboard final:public QDialog {
public:
    using Provider=std::function<DiagnosticSnapshot()>;
    using MemoryProvider=std::function<std::optional<GpuMemorySample>()>;
    DiagnosticsDashboard(QWidget *parent,Provider provider,MemoryProvider memory,
                         HistoricalDiagnostics::RecordingReader recording={},HistoricalDiagnostics::ActiveReader active={})
        :QDialog(parent),provider_(std::move(provider)),memory_(std::move(memory)){
        setObjectName("aftermarket-diagnostics-dashboard");
        setWindowTitle("Plugin diagnostics");
        resize(780,480);
        auto *layout=new QVBoxLayout(this);
        memoryLabel_=new QLabel(this);
        memoryLabel_->setObjectName("aftermarket-diagnostics-memory");
        memoryLabel_->setTextFormat(Qt::PlainText);
        memoryLabel_->setWordWrap(true);
        layout->addWidget(memoryLabel_);
        auto *explanation=new QLabel("Device VRAM includes other applications. Cache bytes are logical allocations. Changes are work events since the previous refresh, not frame-time savings.",this);
        explanation->setWordWrap(true);
        layout->addWidget(explanation);
        table_=new QTableWidget(0,6,this);
        table_->setObjectName("aftermarket-diagnostics-table");
        table_->setHorizontalHeaderLabels({"Plugin","Instance","Metric","Count / size","Change","Status"});
        table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table_->setSelectionBehavior(QAbstractItemView::SelectRows);
        table_->setSelectionMode(QAbstractItemView::SingleSelection);
        table_->setAlternatingRowColors(true);
        table_->verticalHeader()->hide();
        auto *header=table_->horizontalHeader();
        header->setSectionResizeMode(QHeaderView::ResizeToContents);
        header->setSectionResizeMode(1,QHeaderView::Stretch);
        header->setSectionResizeMode(2,QHeaderView::Stretch);
        header->setSectionResizeMode(5,QHeaderView::Stretch);
        table_->setWordWrap(false);
        layout->addWidget(table_,1);
        interval_=new QLabel(this);
        interval_->setWordWrap(true);
        layout->addWidget(interval_);
        auto *actions=new QHBoxLayout;
        auto *refresh=new QPushButton("Refresh",this);
        refresh->setObjectName("aftermarket-diagnostics-refresh");
        auto *copy=new QPushButton("Copy report",this);
        live_=new QCheckBox("Live (1 s)",this);
        live_->setObjectName("aftermarket-diagnostics-live");
        retry_=new QPushButton("Retry selected model",this);retry_->setObjectName("aftermarket-diagnostics-retry");retry_->setEnabled(false);
        actions->addWidget(refresh);actions->addWidget(retry_);actions->addWidget(copy);actions->addWidget(live_);actions->addStretch();
        auto *history=new QPushButton("Historical reports…",this);
        history->setObjectName("aftermarket-diagnostics-historical");
        actions->insertWidget(actions->count()-1,history);
        connect(history,&QPushButton::clicked,this,[this,recording=std::move(recording),active=std::move(active)]{
            if(auto *existing=findChild<QDialog*>("aftermarket-historical-diagnostics",Qt::FindDirectChildrenOnly)){
                existing->raise();existing->activateWindow();return;
            }
            auto *dialog=new HistoricalDiagnostics(this,recording,active);
            dialog->setAttribute(Qt::WA_DeleteOnClose);
            dialog->open();
        });
        auto *close=new QPushButton("Close",this);actions->addWidget(close);
        layout->addLayout(actions);
        timer_.setInterval(1000);
        connect(&timer_,&QTimer::timeout,this,[this]{if(isVisible())refreshNow();});
        connect(table_,&QTableWidget::itemSelectionChanged,this,[this]{updateRetry();});
        connect(retry_,&QPushButton::clicked,this,[this]{
            const auto selected=selectedInstance();if(!selected)return;
            // Copy the weak identity and revision before the confirmation dialog
            // runs its nested event loop; never retarget based on a row number.
            const auto target=*selected;
            QPointer<DiagnosticsDashboard> alive(this);
            bool confirmed=false;
            if(target.recovery.clearRequired){
                confirmed=QMessageBox::question(this,"Retry interrupted initialization", "Retry this exact model configuration? OBS previously exited during initialization. This can crash again. A live initialization lock cannot be overridden.",QMessageBox::Yes|QMessageBox::Cancel,QMessageBox::Cancel)==QMessageBox::Yes;
                if(!alive||!confirmed)return;
            }
            const bool accepted=requestRecovery(target,confirmed);
            refreshNow();
            interval_->setText((accepted?QStringLiteral("Retry requested; watch model status. "):QStringLiteral("Retry not accepted; source or status may have changed. "))+interval_->text());
        });
        connect(refresh,&QPushButton::clicked,this,[this]{refreshNow();});
        connect(copy,&QPushButton::clicked,this,[this]{QApplication::clipboard()->setText(report_);});
        connect(close,&QPushButton::clicked,this,&QDialog::close);
        connect(live_,&QCheckBox::toggled,this,[this](bool checked){
            if(checked&&isVisible())timer_.start();else timer_.stop();
        });
    }
    bool samplingActive()const{return timer_.isActive();}
protected:
    void showEvent(QShowEvent *e)override{
        QDialog::showEvent(e);
        refreshNow();
        if(live_->isChecked())timer_.start();
    }
    void hideEvent(QHideEvent *e)override{
        timer_.stop();
        previous_={};
        elapsed_.invalidate();
        QDialog::hideEvent(e);
    }
private:
    const DiagnosticInstance* selectedInstance()const{
        const auto selected=table_->selectedItems();if(selected.isEmpty())return nullptr;
        const int row=selected.first()->row();
        if(row<0||row>=rowInstances_.size())return nullptr;
        const int index=rowInstances_[row];return index>=0&&index<previous_.instances.size()?&previous_.instances[index]:nullptr;
    }
    void updateRetry(){const auto*item=selectedInstance();retry_->setEnabled(item&&item->enabled&&item->recovery.available);}
    static QString bytes(uint64_t n){
        if(n<1024)return QString::number(n)+" B";
        if(n<1024*1024)return QString::number(double(n)/1024.,'f',1)+" KiB";
        return QString::number(double(n)/(1024.*1024.),'f',1)+" MiB";
    }
    QString change(const DiagnosticInstance &instance,const DiagnosticMetric &metric)const{
        if(!instance.identity||!instance.enabled||!metric.value||metric.bytes)return "—";
        for(const auto &before:previous_.instances){
            if(static_cast<obs_weak_source_t*>(before.identity)!=static_cast<obs_weak_source_t*>(instance.identity)||
               before.plugin!=instance.plugin||!before.enabled)continue;
            for(const auto &old:before.metrics){
                if(old.label!=metric.label||old.bytes||!old.value)continue;
                if(*old.value>*metric.value)return "—";
                const auto delta=*metric.value-*old.value;
                return delta?"+"+QString::number(delta):QStringLiteral("0");
            }
        }
        return "—";
    }
    void refreshNow(){
        auto current=provider_?provider_():DiagnosticSnapshot{};
        const auto memory=memory_?memory_():std::nullopt;
        const QString vram=memory&&memory->valid()?
            QString("Device VRAM (%1): %2 / %3 GiB").arg(memory->label)
                .arg(double(memory->usedBytes)/(1024.*1024.*1024.),0,'f',1)
                .arg(double(memory->totalBytes)/(1024.*1024.*1024.),0,'f',1):
            QStringLiteral("Device VRAM: Unavailable");
        QString budget=current.budget?
            "Renderloom cache budget: "+bytes(current.budget->reserved)+" / "+bytes(current.budget->limit):
            QStringLiteral("Renderloom cache budget: Unavailable");
        if(current.budget&&current.budget->priorityLimit)
            budget+=" · Current cache allowance: "+bytes(*current.budget->priorityLimit);
        const QString shaderBudget=current.shaderGraphReserved?
            "HyperShader graph reservations: "+bytes(*current.shaderGraphReserved):
            QStringLiteral("HyperShader graph reservations: Unavailable");
        memoryLabel_->setText(vram+"\n"+budget+"\n"+shaderBudget);
        const bool hadPrevious=elapsed_.isValid();
        const auto ms=hadPrevious?elapsed_.restart():0;
        if(!hadPrevious)elapsed_.start();
        const auto scroll=table_->verticalScrollBar()->value();
        OBSWeakSource selectedIdentity;
        if(const auto*selected=selectedInstance())selectedIdentity=selected->identity;
        const QSignalBlocker block(table_);
        table_->clearSelection();rowInstances_.clear();
        table_->setUpdatesEnabled(false);
        int count=0;for(const auto &instance:current.instances)count+=int(instance.metrics.size());
        table_->setRowCount(count);
        int row=0;
        QStringList copied{vram,budget,shaderBudget,current.details,"","Changes since previous refresh:"};
        int selectedRow=-1,index=0;
        for(const auto &instance:current.instances){
            for(const auto &metric:instance.metrics){
                const QString value=metric.value?(metric.bytes?bytes(*metric.value):QString::number(*metric.value)):QStringLiteral("Unavailable");
                const QString delta=change(instance,metric);
                const QString label=instance.name+(instance.enabled?"":" (disabled)");
                const QStringList cells{instance.plugin,label,metric.label,value,delta,instance.status.isEmpty()?QStringLiteral("—"):instance.status};
                for(int column=0;column<cells.size();++column){
                    auto *item=table_->item(row,column);
                    if(!item){
                        item=new QTableWidgetItem;
                        if(column==3||column==4)item->setTextAlignment(Qt::AlignRight|Qt::AlignVCenter);
                        table_->setItem(row,column,item);
                    }
                    if(item->text()!=cells[column])item->setText(cells[column]);
                    if(item->toolTip()!=instance.status)item->setToolTip(instance.status);
                }
                copied<<instance.plugin+" / "+label+" / "+metric.label+": "+value+" (change "+delta+")";
                rowInstances_.append(index);
                if(selectedRow<0&&selectedIdentity&&instance.identity&&static_cast<obs_weak_source_t*>(selectedIdentity)==static_cast<obs_weak_source_t*>(instance.identity))selectedRow=row;
                ++row;
            }
            ++index;
        }
        table_->setUpdatesEnabled(true);
        table_->verticalScrollBar()->setValue(scroll);
        interval_->setText((count==0?QStringLiteral("No supported plugin instances found. "):QString{})+
            (hadPrevious?QString("Interval: %1 s. ").arg(double(ms)/1000.,0,'f',1):QStringLiteral("First sample. "))+
            (current.truncated?QStringLiteral("Instance list limited. "):QString{})+
            "— means no comparable sample; disabled or reset counters establish a new baseline.");
        report_=copied.join('\n');
        previous_=std::move(current);
        if(selectedRow>=0)table_->selectRow(selectedRow);
        updateRetry();
    }
    Provider provider_;
    MemoryProvider memory_;
    QTimer timer_;
    QElapsedTimer elapsed_;
    DiagnosticSnapshot previous_;
    QLabel *memoryLabel_=nullptr,*interval_=nullptr;
    QTableWidget *table_=nullptr;
    QCheckBox *live_=nullptr;
    QPushButton *retry_=nullptr;
    QList<int> rowInstances_;
    QString report_;
};
}
