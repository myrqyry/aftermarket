#pragma once
#include "shared-synapse/historical/obs-log-diagnostics.hpp"
#include "shared-synapse/historical/obs-crash-diagnostics.hpp"
#include "shared-synapse/historical/recording-health.hpp"
#include "shared-synapse/historical/recording-probe.hpp"
#include <QDialog>
#include <QFileDialog>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHideEvent>
#include <QClipboard>
#include <QApplication>
#include <QPointer>

namespace augment {
// Explicit operator-selected evidence; separate from live dashboard sampling.
class HistoricalDiagnostics final : public QDialog {
public:
    using RecordingReader=std::function<QJsonObject()>;
    using ActiveReader=std::function<bool()>;
    HistoricalDiagnostics(QWidget *parent,RecordingReader recording,ActiveReader active)
        :QDialog(parent),recording_(std::move(recording)),active_(std::move(active)){
        setObjectName("aftermarket-historical-diagnostics");
        setWindowTitle("Historical diagnostics");
        resize(620,420);
        auto *layout=new QVBoxLayout(this);
        auto *hint=new QLabel("Select a saved OBS log or Windows crash report, or inspect a completed recording. Findings are local, read-only and not a root-cause verdict.",this);
        hint->setWordWrap(true);layout->addWidget(hint);
        auto *files=new QHBoxLayout;
        log_=button("Open OBS log…","aftermarket-historical-log",files);
        crash_=button("Open crash report…","aftermarket-historical-crash",files);
        layout->addLayout(files);
        auto *media=new QHBoxLayout;
        storage_=button("Recording health","aftermarket-historical-storage",media);
        probe_=button("Probe recording…","aftermarket-historical-probe",media);
        layout->addLayout(media);
        review_=new QPlainTextEdit(this);
        review_->setObjectName("aftermarket-historical-review");
        review_->setReadOnly(true);
        review_->setPlaceholderText("No historical report selected.");
        layout->addWidget(review_,1);
        auto *actions=new QHBoxLayout;
        clear_=button("Clear","aftermarket-historical-clear",actions);
        copy_=button("Copy findings","aftermarket-historical-copy",actions);
        actions->addStretch();
        auto *close=new QPushButton("Close",this);actions->addWidget(close);
        layout->addLayout(actions);
        connect(log_,&QPushButton::clicked,this,[this]{choose(0);});
        connect(crash_,&QPushButton::clicked,this,[this]{choose(1);});
        connect(probe_,&QPushButton::clicked,this,[this]{choose(2);});
        connect(storage_,&QPushButton::clicked,this,[this]{
            if(recording_&&!probeTask_.busy()){++epoch_;review_->setPlainText(synapse::recording_health_review(recording_()));sync();}
        });
        connect(clear_,&QPushButton::clicked,this,[this]{retire();sync();});
        connect(copy_,&QPushButton::clicked,this,[this]{if(!probeTask_.busy())QApplication::clipboard()->setText(review_->toPlainText());});
        connect(close,&QPushButton::clicked,this,&QDialog::close);
        probeTask_.onFinished=[this](const QJsonObject &report){
            if(probeEpoch_==epoch_&&isVisible()){
                if(active_&&active_())review_->setPlainText("Recording became active; probe findings retired.");
                else {
                    auto selected=report;selected["selection"]="selected_file";
                    review_->setPlainText(synapse::recording_probe_review(selected));
                }
            }
            sync();
        };
        sync();
    }
    ~HistoricalDiagnostics() override {probeTask_.onFinished={};probeTask_.cancel();}
protected:
    void hideEvent(QHideEvent *e) override {retire();sync();QDialog::hideEvent(e);}
private:
    QPushButton *button(const QString &title,const char *id,QHBoxLayout *row){
        auto *b=new QPushButton(title,this);b->setObjectName(id);row->addWidget(b);return b;
    }
    void retire(){++epoch_;probeTask_.cancel();review_->clear();}
    void sync(){
        const bool busy=probeTask_.busy();
        log_->setEnabled(!busy);crash_->setEnabled(!busy);
        storage_->setEnabled(!busy&&bool(recording_));
        probe_->setEnabled(!busy);
        clear_->setEnabled(busy||!review_->toPlainText().isEmpty());
        clear_->setText(busy?"Cancel probe":"Clear");
        copy_->setEnabled(!busy&&!review_->toPlainText().isEmpty());
    }
    void choose(int kind){
        if(probeTask_.busy())return;
        if(kind==2&&active_&&active_()){
            ++epoch_;review_->setPlainText("Stop recording before probing completed media.");sync();return;
        }
        auto *picker=new QFileDialog(this,kind==0?"Select OBS log":kind==1?"Select Windows OBS crash report":"Select completed recording");
        picker->setAttribute(Qt::WA_DeleteOnClose);
        picker->setOption(QFileDialog::DontUseNativeDialog);
        picker->setFileMode(QFileDialog::ExistingFile);
        picker->setNameFilter(kind==2?"Recording files (*.mkv *.webm *.mp4 *.mov *.flv *.ts)":"Text reports (*.txt *.log)");
        const auto epoch=epoch_;
        connect(picker,&QFileDialog::accepted,this,[this,picker,epoch,kind]{
            if(epoch!=epoch_||!isVisible()||probeTask_.busy())return;
            const auto files=picker->selectedFiles();if(files.size()!=1)return;
            ++epoch_;
            if(kind==0)review_->setPlainText(synapse::obs_log_review(synapse::analyze_obs_log_file(files.first())));
            else if(kind==1)review_->setPlainText(synapse::obs_crash_review(synapse::analyze_obs_crash_file(files.first())));
            else {
                if(active_&&active_()){review_->setPlainText("Stop recording before probing completed media.");sync();return;}
                probeEpoch_=epoch_;review_->setPlainText("Probing local recording metadata…");
                probeTask_.start(files.first());
            }
            sync();
        });
        picker->open();
    }
    RecordingReader recording_;
    ActiveReader active_;
    synapse::RecordingMediaProbe probeTask_;
    uint64_t epoch_=0,probeEpoch_=0;
    QPlainTextEdit *review_=nullptr;
    QPushButton *log_=nullptr,*crash_=nullptr,*storage_=nullptr,*probe_=nullptr,*clear_=nullptr,*copy_=nullptr;
};
}
