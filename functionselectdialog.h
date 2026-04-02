#ifndef FUNCTIONSELECTDIALOG_H
#define FUNCTIONSELECTDIALOG_H

#include <QDialog>
#include <QWidget>

namespace Ui {
class FunctionSelectDialog;
}

class FunctionSelectDialog : public QDialog
{
    Q_OBJECT

public:
    explicit FunctionSelectDialog(QWidget *parent = nullptr);
    ~FunctionSelectDialog();

private slots:
    void onClockClicked();
    void onBackClicked();

private:
    Ui::FunctionSelectDialog *ui;
};

#endif // FUNCTIONSELECTDIALOG_H
