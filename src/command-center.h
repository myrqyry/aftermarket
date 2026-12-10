#pragma once
#include "quick-find.h"
#include <QObject>
#include <QPointer>
#include <QLineEdit>
#include <functional>
class QMainWindow;
class QMenuBar;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QDialog;
class QMessageBox;
class QPushButton;
namespace augment {
struct CommandChoice {QString id,label,group;bool confirm=false;};
class CommandCenter final:public QObject {
public:
 using SourceRunner=std::function<bool(const QuickFindEntry&)>;
 using Commands=std::function<QList<CommandChoice>()>;
 using Runner=std::function<bool(const QString&)>;
 CommandCenter(QMainWindow *,QuickFind::Provider,SourceRunner,Commands,Runner,SourceRunner noteRunner={},SourceRunner inspectRunner={});
 ~CommandCenter()override;
 QLineEdit *launcher()const{return field_.data();}
 void open(const QString &initial={});
 void detach();
 void invalidateCollection();
protected:
 bool eventFilter(QObject *,QEvent *)override;
private:
 void scheduleLayout();
 void layoutField();
 void updateResults();
 void activate();
 bool switchEmptySearchToCommands();
 void updateInspectButton();
 void inspectCurrent();
 QPointer<QMainWindow> main_;
 QPointer<QMenuBar> bar_;
 QPointer<QLineEdit> field_,input_;
 QPointer<QDialog> popup_;
 QPointer<QListWidget> list_;
 QPointer<QMessageBox> confirm_;
 QPointer<QPushButton> inspectButton_;
 QuickFind::Provider sourceProvider_;
 SourceRunner sourceRunner_,noteRunner_,inspectRunner_;
 void editNote(QListWidgetItem *);
 Commands commandProvider_;
 Runner runner_;
 QList<QuickFindEntry> sources_,hits_;
 QList<CommandChoice> commands_,commandHits_;
 quint64 collectionGeneration_=0;
 bool sourceLoaded_=false,commandsLoaded_=false,scheduled_=false,commandMode_=false,commandSuggestion_=false;
};
}
