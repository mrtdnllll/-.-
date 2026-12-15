#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_Button_clicked();      // Изменилось на on_Button_clicked
    void on_btnLogout_clicked();   // Клик по кнопке "Выйти" (создана в коде)

private:
    Ui::MainWindow *ui;
};
#endif // MAINWINDOW_H