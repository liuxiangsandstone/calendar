#ifndef TIMESHOWTHREAD_H
#define TIMESHOWTHREAD_H
#include<QString>
#include <QThread>


class timeshowthread : public QThread
{
    Q_OBJECT
public:
    timeshowthread();
signals:
    void sendTime(QString);
protected:
    void run() override;
};

#endif
