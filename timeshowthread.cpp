#include "timeshowthread.h"
#include<QDebug>
#include<QTime>

timeshowthread::timeshowthread() {
    qDebug() << "定时器timeshowThread constructed";
}

void timeshowthread::run(){
    //不断获取当前时间
    while(1)
    {
        QDateTime current_date_time = QDateTime::currentDateTime();
        QString current_time = current_date_time.toString("hh:mm:ss");
        emit sendTime(current_time);
        sleep(1);
    }
}
