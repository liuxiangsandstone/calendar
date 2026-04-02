#include "eventlistwindow.h"
#include "ui_eventlistwindow.h"
#include <QDebug>
#include <QMessageBox>
#include <QSqlError>
#include <QAbstractItemView>

EventListWindow::EventListWindow(QDate date, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::EventListWindow)
    , selectedDate(date)
{
    ui->setupUi(this);
    this->setGeometry(QRect(0, 0, 800, 480));
    this->setFixedSize(800, 480);

    // 初始化数据库
    initDatabase();

    // 加载事件数据
    loadEvents();
}

EventListWindow::~EventListWindow()
{
    // 关闭数据库连接
    if (database.isOpen()) {
        database.close();
    }
    delete ui;
}

void EventListWindow::initDatabase()
{
    // 如果数据库连接已经存在，先关闭
    if (database.isOpen()) {
        database.close();
    }

    // 创建数据库连接
    if (QSqlDatabase::contains("event_list_connection")) {
        database = QSqlDatabase::database("event_list_connection");
    } else {
        database = QSqlDatabase::addDatabase("QSQLITE", "event_list_connection");
    }

    // 设置数据库文件路径
    database.setDatabaseName("../../calendar_events.db");

    // 打开数据库
    if (!database.open()) {
        qDebug() << "数据库打开失败:" << database.lastError().text();
        QMessageBox::critical(this, "错误", "无法打开数据库！");
        return;
    }

    qDebug() << "数据库连接成功，日期:" << selectedDate.toString("yyyy-MM-dd");
}

void EventListWindow::loadEvents()
{
    // 清空表格
    ui->tableWidget->setRowCount(0);

    // 设置表格列数
    ui->tableWidget->setColumnCount(5);

    // 设置列标题
    QStringList headers;
    headers << "日期" << "时间" << "事件" << "优先级" << "提醒状态";
    ui->tableWidget->setHorizontalHeaderLabels(headers);

    // 设置列宽
    ui->tableWidget->setColumnWidth(0, 120);  // 日期
    ui->tableWidget->setColumnWidth(1, 100);  // 时间
    ui->tableWidget->setColumnWidth(2, 250);  // 事件
    ui->tableWidget->setColumnWidth(3, 80);   // 优先级
    ui->tableWidget->setColumnWidth(4, 100);  // 提醒状态

    // 查询数据库
    QString dateStr = selectedDate.toString("yyyy-MM-dd");
    QString queryStr = QString("SELECT date, time, event, priority, reminded FROM events WHERE date = '%1'").arg(dateStr);

    QSqlQuery query(database);
    if (!query.exec(queryStr)) {
        qDebug() << "查询失败:" << query.lastError().text();
        QMessageBox::critical(this, "错误", "查询数据失败！");
        return;
    }

    // 填充数据到表格
    int row = 0;
    while (query.next()) {
        ui->tableWidget->insertRow(row);

        // 日期
        QTableWidgetItem *dateItem = new QTableWidgetItem(query.value(0).toString());
        dateItem->setTextAlignment(Qt::AlignCenter);
        ui->tableWidget->setItem(row, 0, dateItem);

        // 时间
        QTableWidgetItem *timeItem = new QTableWidgetItem(query.value(1).toString());
        timeItem->setTextAlignment(Qt::AlignCenter);
        ui->tableWidget->setItem(row, 1, timeItem);

        // 事件
        QTableWidgetItem *eventItem = new QTableWidgetItem(query.value(2).toString());
        ui->tableWidget->setItem(row, 2, eventItem);

        // 优先级
        int priority = query.value(3).toInt();
        QTableWidgetItem *priorityItem = new QTableWidgetItem(QString::number(priority));
        priorityItem->setTextAlignment(Qt::AlignCenter);
        ui->tableWidget->setItem(row, 3, priorityItem);

        // 提醒状态
        int reminded = query.value(4).toInt();
        QTableWidgetItem *remindItem = new QTableWidgetItem(reminded == 1 ? "已提醒" : "未提醒");
        remindItem->setTextAlignment(Qt::AlignCenter);
        ui->tableWidget->setItem(row, 4, remindItem);

        row++;
    }

    // 设置表格行高
    for (int i = 0; i < ui->tableWidget->rowCount(); i++) {
        ui->tableWidget->setRowHeight(i, 35);
    }

    // 设置表格选择行为
    ui->tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableWidget->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableWidget->setEditTriggers(QAbstractItemView::NoEditTriggers);

    qDebug() << "加载了" << row << "条事件记录";
}

void EventListWindow::on_pushButton_back_clicked()
{
    qDebug() << "Back button clicked";
    emit backToMain();  // 发送返回信号
    this->close();      // 关闭当前窗口
}
