#ifndef MYCALENDARWIDGET_H
#define MYCALENDARWIDGET_H
#include <QCalendarWidget>
#include <QMouseEvent>
#include <QDialog>
#include <QTableView>
#include <QEvent>
#include <QObject>
#include <QLineEdit>
#include <QTimeEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QMessageBox>

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>   //执行SQL语句
#include <QByteArray>
#include <QObject>

#include <QDebug>
#include <QLabel>
#include <QTimer>

class MyCalendarWidget: public QCalendarWidget
{
    Q_OBJECT
public:
    //自定义构造函数，在父窗口上显示
    explicit MyCalendarWidget(QWidget *parent = nullptr);
protected:
    // 重写事件过滤器
    bool eventFilter(QObject *obj, QEvent *event) override;
private:
    // 初始化数据库
    void initDatabase();
    // 显示事件编辑对话
    void showEventDialog(const QDate &date);
    // 用于区分单击和双击的计时器
    QTimer *m_clickTimer;
    QDate m_clickedDate;
signals:
    //传递选中日期信号
    void dateSelected(const QDate &date);
    //自己定义的槽函数，只能在类部被触发/调用
private slots:
    void handleEventSaved(QDate date,QString time, QString title,QString level);
};

#endif // MYCALENDARWIDGET_H
