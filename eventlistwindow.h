#ifndef EVENTLISTWINDOW_H
#define EVENTLISTWINDOW_H

#include <QDialog>
#include <QDate>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QMainWindow>

namespace Ui {
class EventListWindow;
}

class EventListWindow : public QDialog
{
    Q_OBJECT

public:
    explicit EventListWindow(QDate date, QWidget *parent = nullptr);
    ~EventListWindow();

signals:
    void backToMain();  // 返回主窗口信号

private slots:
    void on_pushButton_back_clicked();  // 返回按钮点击槽函数

private:
    Ui::EventListWindow *ui;
    QDate selectedDate;  // 选中的日期
    QSqlDatabase database;  // 数据库连接对象
    void initDatabase();  // 初始化数据库连接
    void loadEvents();    // 从数据库加载事件并显示
};

#endif // EVENTLISTWINDOW_H
