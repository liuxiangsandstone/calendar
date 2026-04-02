#include "mycalendarwidget.h"
#include "eventwindow.h"

MyCalendarWidget::MyCalendarWidget(QWidget *parent)
    : QCalendarWidget(parent) {
    qDebug() << "自定义日历类构造函数执行了！";
    qDebug() << "MyCalendarWidget constructed||自定义日历初始化";
    // 初始化数据库
    initDatabase();

    // 创建点击计时器，用于区分单击和双击
    m_clickTimer = new QTimer(this);
    m_clickTimer->setSingleShot(true);
    connect(m_clickTimer, &QTimer::timeout, this, [this]() {
        // 单击处理：延迟 300ms 后如果没有双击，则触发单击事件
        emit dateSelected(m_clickedDate);
        qDebug() << "单击选中日期：" << m_clickedDate.toString();
    });

    // 关键：安装事件过滤器到内部视图
    // QCalendarWidget 内部使用 QTableView 来显示日历
    QTableView *tableView = findChild<QTableView*>("qt_calendar_calendarview");
    if (tableView) {
        tableView->viewport()->installEventFilter(this);
        qDebug() << "事件过滤器安装成功！";
    } else {
        qDebug() << "警告：无法找到内部视图！";
    }
}

// 事件过滤器：捕获内部视图的鼠标事件
bool MyCalendarWidget::eventFilter(QObject *obj, QEvent *event)
{
    // 只处理鼠标按下和双击事件
    if (event->type() == QEvent::MouseButtonPress) {
        QMouseEvent *mouseEvent = static_cast<QMouseEvent*>(event);
        if (mouseEvent->button() == Qt::LeftButton) {
            qDebug() << "检测到鼠标按下事件！";
            // 保存当前点击的日期
            m_clickedDate = selectedDate();
            // 启动计时器，如果在 300ms 内没有双击，则触发单击事件
            m_clickTimer->start(300);
        }
    } else if (event->type() == QEvent::MouseButtonDblClick) {
        QMouseEvent *mouseEvent = static_cast<QMouseEvent*>(event);
        if (mouseEvent->button() == Qt::LeftButton) {
            qDebug() << "检测到双击事件！";
            // 停止单击计时器
            m_clickTimer->stop();
            // 获取双击选中的日期
            QDate selectedDate = this->selectedDate();
            qDebug() << "双击选中日期：" << selectedDate.toString();

            // 弹出事件编辑窗口
            showEventDialog(selectedDate);
            return true; // 事件已处理
        }
    }

    // 其他事件交给父类处理
    return QCalendarWidget::eventFilter(obj, event);
}

void MyCalendarWidget::initDatabase()
{
    //初始化连接对象,使用静态函数addDatabase
    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE");
    //设置数据库名字,建议带路径,如果存在,直接打开,如果不存在,则自动创建
    db.setDatabaseName("../../calendar_events.db");
    // 打开连接，成功或失败，给出相应的提示对话框
    bool ok = db.open();
    if (!ok)
    {
        //最后一次的错误信息
        QMessageBox::information(nullptr,"tip",db.lastError().text());
        return;
    }
    qDebug() << "connect db success!";

    //创建用户表格（IF NOT EXISTS 确保只创建一次）
    QString sql = "CREATE TABLE IF NOT EXISTS events ("
                  "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                  "date TEXT NOT NULL, "
                  "time TEXT NOT NULL, "
                  "event TEXT NOT NULL,"
                  "priority INTEGER NOT NULL)";

    // 创建用来执行SQL语句的对象，强烈建议在使用的地方去创建使用它，即局域变量
    QSqlQuery query(db);
    query.clear();
    // 执行SQL语句
    ok = query.exec(sql);
    if (!ok )
    {
        qDebug() << "select error: " << query.lastError().text();
        return;
    }
    qDebug() << "create event table success!";

    // ========== 修复核心：先检查列是否存在，不存在再添加 ==========
    // 1. 查询表的列信息，检查reminded列是否存在 reminded检查是否提醒，默认为0没有提醒
    query.clear();
    sql = "PRAGMA table_info(events);"; // SQLite专用：查询表结构
    ok = query.exec(sql);
    bool columnExists = false;
    if (ok) {
        // 遍历查询结果，检查是否有reminded列
        while (query.next()) {
            QString columnName = query.value(1).toString(); // 第1列是列名
            if (columnName == "reminded") {
                columnExists = true;
                break;
            }
        }
    } else {
        qDebug() << "Failed to query table info:" << query.lastError().text();
        return;
    }

    // 2. 只有列不存在时，才执行添加列操作
    if (!columnExists) {
        query.clear();
        sql = "ALTER TABLE events ADD COLUMN reminded INTEGER DEFAULT 0;";
        ok = query.exec(sql);
        if (ok) {
            qDebug() << "Column 'reminded' added successfully.";
        } else {
            qDebug() << "Failed to add column 'reminded':" << query.lastError().text();
        }
    } else {
        qDebug() << "Column 'reminded' already exists, skipping...";
    }
}
//点击确认后保存数据到数据库
void MyCalendarWidget::handleEventSaved(QDate date, QString time, QString title, QString level)
{
    // 1. 先校验输入合法性（避免空值/非法优先级导致数据库插入失败）
    if (title.isEmpty()) {
        QMessageBox::warning(this, tr("输入错误"), tr("事件标题不能为空！"));
        return;
    }
    bool ok;
    int priority = level.toInt(&ok);
    if (!ok || priority < 0 || priority > 3) { // 假设优先级是0-3，可根据你的规则调整
        QMessageBox::warning(this, tr("输入错误"), tr("紧急程度格式错误！"));
        return;
    }

    // 2. 插入语句新增reminded字段（默认0，未提醒）
    QSqlQuery query;
    query.prepare("INSERT INTO events (date, time, event, priority, reminded) "
                  "VALUES (:date, :time, :event, :priority, 0)"); // 显式赋值0，更清晰
    query.bindValue(":date", date.toString("yyyy-MM-dd"));
    query.bindValue(":time", time);
    query.bindValue(":event", title);
    query.bindValue(":priority", priority);

    if (!query.exec()) {
        QMessageBox::warning(this, tr("数据库错误"), "失败原因为"+query.lastError().text());
    } else {
        QMessageBox::information(this, tr("成功"), tr("事件已保存"));
        qDebug()<<"添加了日期："<<date.toString("yyyy-MM-dd")
                 <<"时间"<<time<<"事件"<<title<<"紧急程度"<<level;
    }
}

// 显示事件编辑对话框
void MyCalendarWidget::showEventDialog(const QDate &date)
{
    EventWindow *eventWindow = new EventWindow(date, this);
    eventWindow->setModal(true);  // 设置为模态对话框
    eventWindow->setAttribute(Qt::WA_DeleteOnClose);  // 关闭时自动删除

    // 连接保存事件信号到处理槽
    connect(eventWindow, &EventWindow::saveEvent, this, &MyCalendarWidget::handleEventSaved);

    eventWindow->exec();  // 使用 exec() 作为模态对话框
}

