#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QWidget>
#include <QMainWindow>
#include <fcntl.h>
#include <QDebug>
#include <QMessageBox>
#include<QTimer>
#include <unistd.h>
#include <QMutex>
#include"timeshowthread.h"
#include "mycalendarwidget.h"
#include "eventlistwindow.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    // 设备操作互斥锁
    QMutex deviceMutex;
    //主界面
    Ui::MainWindow *ui;
    //自定义的日历功能
    MyCalendarWidget *customCalendar;
    //时间线程
    timeshowthread *TimeshowThread;
    //触发闹钟提醒
    QTimer *BuzzerTimer;
    // 定时检查器
    QTimer *checkTimer;
    //事件列表窗口
    EventListWindow *eventListWindow;
//私有槽调用函数
private slots:
    //时间设置+触发闹钟
    void DisplayTime(QString time);
    // 检查即将到来的事务
    void checkUpcomingEvents();
    //启动闹钟响
    void Buzzer();
    //设置按钮
    void on_pushButton_3_clicked();
    void on_pushButton_alert_clicked();
    void on_pushButton_2_clicked();
    void on_pushButton_R_clicked();
    void on_pushButton_G_clicked();
    // 从事件列表窗口返回
    void onEventListBack();
};
#endif // MAINWINDOW_H

