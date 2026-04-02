#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "eventlistwindow.h"
//闹钟开启变量
bool alart = false;
//蜂鸣器提醒，闪耀灯提醒
int fd_buzzer,fd_led;
bool timesup = false;

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , eventListWindow(nullptr)
{
    ui->setupUi(this);
    this->setGeometry(QRect(0,0,800,480));
    this->setFixedSize(800,480);
    //设置其时间显示外观格式
    ui->lcdNumber->setDigitCount(8);
    ui->lcdNumber->setFixedSize(260,60);
    ui->lcdNumber->setPalette(Qt::gray);
    ui->lcdNumber->setStyleSheet("border:1px solid green;background:silver;");

    //使用自己创建的日历类
    customCalendar = new MyCalendarWidget{ui->groupBox_2};
    customCalendar->setGeometry(QRect(10, 30, 296, 229));
    customCalendar->setVerticalHeaderFormat(QCalendarWidget::NoVerticalHeader);
    customCalendar->setLocale(QLocale::Chinese);
    customCalendar->setSelectedDate(QDate::currentDate());

    // 确保 groupBox_2 不会拦截事件
    ui->groupBox_2->setAttribute(Qt::WA_TransparentForMouseEvents, false);

    customCalendar->show();
    // 如果需要在主窗口中处理日期选择事件
    connect(customCalendar, &MyCalendarWidget::dateSelected, this, [=](const QDate &date) {
        qDebug() << "日期选择信号收到 - 日期:" << date.toString();
        ui->dateTimeEdit->setDate(date);
    });

    //设置日期时间格式
    ui->dateTimeEdit->setLocale(QLocale::Chinese);
    ui->dateTimeEdit->setDisplayFormat("yyyy-MM-dd");
    ui->dateTimeEdit->setDateTime(QDateTime::currentDateTime());
    ui->timeEdit->setDisplayFormat("HH:mm:ss");
    ui->label->setStyleSheet("color:rgb(0,0,170)");
    ui->label_R->setStyleSheet("color:rgb(250,0,0)");
    ui->label_G->setStyleSheet("color:rgb(0,250,0)");
    ui->label_B->setStyleSheet("color:rgb(0,0,250)");
    //设置鼠标不可见，在实际屏幕点中不会产生
    // QGuiApplication::setOverrideCursor(QCursor(Qt::BlankCursor));
    TimeshowThread = new timeshowthread();
    //连接信号（Signal）和槽（Slot） 发送者，发送信号， 接收者，要执行的槽函数
    connect(TimeshowThread,SIGNAL(sendTime(QString)),this,SLOT(DisplayTime(QString)));
    //时钟开始跑
    TimeshowThread->start();
    //蜂鸣器闹钟
    fd_buzzer = open("/dev/buzzer",O_RDWR);
    //led闪烁
    fd_led = open("/dev/led",O_RDWR);
    BuzzerTimer = new QTimer();
    BuzzerTimer->setInterval(1000);
    connect(BuzzerTimer,&QTimer::timeout,this,&MainWindow::Buzzer);
    //定时提醒检查是否有事务到时间了
    checkTimer = new QTimer(this);
    //一分钟触发一次
    checkTimer->setInterval(60000);
    connect(checkTimer, &QTimer::timeout, this, &MainWindow::checkUpcomingEvents);
    checkTimer->start();
}

MainWindow::~MainWindow()
{
    delete ui;
}

//闹钟呈现滴答响声
void MainWindow::Buzzer()
{
    QMutexLocker locker(&deviceMutex);
    static unsigned char counter = 60,val =0;
    if(alart == true && timesup == true){
        //响一下滴答滴答的
        if(counter > 0){
            if((counter--)%2==0){
                val = 0;
                write(fd_buzzer,&val,1);
            }else{
                //1不响
                val = 1;
                write(fd_buzzer,&val,1);
            }
        }else{
            timesup =false;
            counter = 60;
        }
    }
    else
    {
        timesup =false;
        val = 1;
        write(fd_buzzer,&val,1);
    }
}

//时间设置+触发闹钟
void MainWindow::DisplayTime(QString time)
{
    // 1. 核心：把线程传来的当前时间显示到 LCD 数字时钟控件上
    ui->lcdNumber->display(time);

    // 2. 午夜重置日历选中日期：当时间到 00:00:00 时，日历自动选中今天
    if(time == "00:00:00")
    {
        customCalendar->setSelectedDate(QDate::currentDate());
    }

    // 3. 闹钟触发逻辑（最关键）
    // QString::compare(a,b)：a和b完全相同返回0 → !0 = true，代表时间匹配
    if(!QString::compare(time,ui->label_alarm->text())&& (alart == true)){
        timesup = true; // 标记"时间到了"，供蜂鸣器函数（Buzzer）使用
        qDebug() << "时间到了！当前时间：" << time; // 调试日志
        // 弹出提示框告诉用户"闹钟时间到了"
        QMessageBox::information(this,QString::fromUtf8("提示"), QString::fromUtf8("闹钟时间到了"));
    }
}

//检查是否到时间了
void MainWindow::checkUpcomingEvents()
{
    QDateTime now = QDateTime::currentDateTime();
    QSqlQuery query;

    // 合并查询条件：今天及以后 + 未提醒过的事件
    QString queryStr = QString("SELECT id, date, time, event, priority FROM events "
                               "WHERE date >= '%1' AND reminded = 0")
                           .arg(now.date().toString("yyyy-MM-dd"));
    if (!query.exec(queryStr)) {
        qDebug() << "闹钟查询Query failed:" << query.lastError().text();
        return;
    }

    while (query.next()) {
        // 解析事件数据（注意这里的字段索引：id 是第0列，date是第1列，以此类推）
        int eventId = query.value(0).toInt(); // 新增：获取事件ID
        QDate eventDate = QDate::fromString(query.value(1).toString(), "yyyy-MM-dd");
        QTime eventTime = QTime::fromString(query.value(2).toString());
        QString eventText = query.value(3).toString();
        int priority = query.value(4).toInt();

        QDateTime eventDateTime(eventDate, eventTime);
        qint64 minutesDiff = now.secsTo(eventDateTime) / 60;
/***
        // 时间差在0-30分钟内，触发提醒并标记为已提醒
        if (minutesDiff >= 0 && minutesDiff <= 30) {
            reminder = new ReminderWindow(eventText, priority, this);
            reminder->show();
            this ->hide();
            // 更新数据库标记（使用事件ID）
            QSqlQuery updateQuery;
            updateQuery.prepare("UPDATE events SET reminded = 1 WHERE id = :id");
            updateQuery.bindValue(":id", eventId);
            if (!updateQuery.exec()) {
                qDebug() << "Update failed:" << updateQuery.lastError().text();
            }
        }
    }
    //互通界面
    connect(reminder,&ReminderWindow::backToCalendar,this,[=]{
        this->show();
        reminder->hide();
    });
**/
    }
}
//按下设置按钮将timeEdit的闹钟时间设置到label_alarm时钟中
void MainWindow::on_pushButton_3_clicked()
{
    ui->label_alarm->setText(ui->timeEdit->sectionText(QTimeEdit::HourSection)+ ":"+
                             ui->timeEdit->sectionText(QTimeEdit::MinuteSection)+ ":"+
                             ui->timeEdit->sectionText(QTimeEdit::SecondSection));

}

//设置闹钟时钟
void MainWindow::on_pushButton_alert_clicked()
{
    if(alart == true){
        alart = false;
        ui->pushButton_alert->setText(QString::fromUtf8("开启"));
        ui->graphicsView->setStyleSheet("border-radius:15px;background-color:rgb(250,0,0);");
    }else
    {
        alart = true;
        ui->pushButton_alert->setText(QString::fromUtf8("关闭"));
        ui->graphicsView->setStyleSheet("border-radius:15px;background-color:rgb(0,250,0);");
    }
}


void MainWindow::on_pushButton_2_clicked()
{
    // 1.获取用户选择的日期
    QDate selectedDate = ui->dateTimeEdit->date();
    // 2.设置日历选中该日期
    customCalendar->setSelectedDate(selectedDate);
}


void MainWindow::on_pushButton_R_clicked()
{

}

//修改事件
void MainWindow::on_pushButton_G_clicked()
{
    // 获取当前选中的日期
    QDate selectedDate = ui->dateTimeEdit->date();

    // 创建并显示事件列表窗口，传递日期参数
    if (!eventListWindow) {
        eventListWindow = new EventListWindow(selectedDate, this);
        // 连接返回信号 - 使用Qt4风格的安全连接方式
        connect(eventListWindow, SIGNAL(backToMain()), this, SLOT(onEventListBack()));
    } else {
        // 如果窗口已存在，重新创建以更新日期
        delete eventListWindow;
        eventListWindow = new EventListWindow(selectedDate, this);
        connect(eventListWindow, SIGNAL(backToMain()), this, SLOT(onEventListBack()));
    }

    eventListWindow->show();
    this->hide();  // 隐藏主窗口
}

// 从事件列表窗口返回
void MainWindow::onEventListBack()
{
    this->show();  // 显示主窗口
    if (eventListWindow) {
        eventListWindow->hide();
    }
}

