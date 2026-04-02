#ifndef EVENTWINDOW_H
#define EVENTWINDOW_H

#include <QDialog>
#include <QDate>
#include <QMainWindow>

namespace Ui {
class EventWindow;
}

class EventWindow : public QDialog
{
    Q_OBJECT

public:
    explicit EventWindow(QDate date, QWidget *parent = nullptr);
    ~EventWindow();
signals:
    void EventToMain();  //事件界面返回到日历界面信号
    void saveEvent(QDate date, QString title, QString time,QString level);  // 保存事件信号

private slots:
    //当点到该按钮时
    void on_pushButton_back_clicked();
    //当点击该按钮时
    void on_pushButton_confirm_clicked();
private:
    Ui::EventWindow *ui;
    QDate currentDate;  // 记录当前选中日期
};

#endif // EVENTWINDOW_H
