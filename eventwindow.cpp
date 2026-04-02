#include "eventwindow.h"
#include "ui_eventwindow.h"

EventWindow::EventWindow(QDate date, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::EventWindow)
    ,currentDate(date)
{
    ui->setupUi(this);
    this->setGeometry(QRect(0,0,800,480));
    this->setFixedSize(800,480);
    //设置日期格式
    QString dateStr = currentDate.toString("yyyy-MM-dd");
    ui->lineEdit_date->setText(dateStr);
    //设置时间
    ui->timeEdit->setDisplayFormat("HH:mm:ss");
}

EventWindow::~EventWindow()
{
    delete ui;
}
//确认添加事件
void EventWindow::on_pushButton_confirm_clicked()
{
    // 获取界面输入的事件内容，时间，紧急程度
    QString text = ui->textEdit->toPlainText();
    QString time = ui->timeEdit->time().toString();
    QString level = ui->lineEdit_level->text();
    // 发送保存信号
    emit saveEvent(currentDate, time,text,level);
    this->close();
}

void EventWindow::on_pushButton_back_clicked()
{
    emit EventToMain();
    this->close();  // 关闭窗口
}

