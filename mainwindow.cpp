#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include <QMessageBox>
#include <QHeaderView>
#include <QTableWidgetItem>
#include <QStackedWidget>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QTabWidget>
#include <QComboBox>
#include <QLocale>
#include <QStyle>
#include <QMap>
#include <QScrollArea>
#include <cmath>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    resize(1100, 720);

    // карточка входа по центру
    ui->loginPage->setFixedSize(400, 380);
    if (!ui->page_2->layout()) {
        QHBoxLayout *loginLayout = new QHBoxLayout(ui->page_2);
        loginLayout->setContentsMargins(0, 0, 0, 0);
        loginLayout->addWidget(ui->loginPage, 0, Qt::AlignCenter);
    }

    // стили (QSS)
    setStyleSheet(R"(
        QMainWindow, QStackedWidget, QWidget#mainPage, QWidget#page_2 {
            background-color: #F4F6F8;
            font-family: 'Segoe UI', Arial, sans-serif;
        }
        QFrame#loginPage, QFrame#whiteCard {
            background-color: #FFFFFF;
            border: 1px solid #E5E7EB;
            border-radius: 16px;
            padding: 20px;
        }
        QLabel#label { font-size: 20px; font-weight: bold; color: #111827; }
        QLineEdit {
            background-color: #FFFFFF;
            border: 1px solid #D1D5DB;
            border-radius: 8px;
            padding: 2px 12px;
            font-size: 14px;
            color: #111827;
        }
        QLineEdit:focus { border: 2px solid #0D6955; }
        QComboBox {
            background-color: #FFFFFF;
            border: 1px solid #D1D5DB;
            border-radius: 8px;
            padding: 2px 12px;
            font-size: 14px;
            color: #111827;
        }
        QPushButton#Button, QPushButton#calcActionBtn {
            background-color: #0D6955;
            color: white;
            border: none;
            border-radius: 8px;
            padding: 8px 16px;
            min-height: 32px;
            font-size: 15px;
            font-weight: bold;
        }
        QPushButton#Button:hover, QPushButton#calcActionBtn:hover { background-color: #0A5242; }

        /* боковое меню */
        QFrame#frame { background-color: #FFFFFF; border-right: 1px solid #E5E7EB; }
        QFrame#frame QPushButton {
            background-color: transparent;
            color: #374151;
            border: none;
            border-radius: 8px;
            padding: 12px 16px;
            text-align: left;
            font-size: 14px;
            font-weight: 600;
            margin: 2px 10px;
        }
        QFrame#frame QPushButton:hover { background-color: #F3F4F6; }
        QFrame#frame QPushButton[active="true"] { background-color: #E6F0ED; color: #0D6955; }

        /* заголовки и зелёная карточка */
        QLabel#pageTitle { font-size: 24px; font-weight: bold; color: #111827; }
        QLabel#sectionTitle { font-size: 16px; font-weight: bold; color: #111827; margin-top: 6px; }
        QFrame#balanceCard { background-color: #0D6955; border-radius: 16px; padding: 24px; }
        QLabel#balanceSubtitle { color: #A7F3D0; font-size: 14px; }
        QLabel#balanceAmount, QLabel#label_4 { color: #FFFFFF; font-size: 28px; font-weight: bold; }
        QLabel#calcDetailLabel { color: #E5E7EB; font-size: 14px; }

        /* вкладки калькуляторов */
        QTabWidget::pane { border: none; margin-top: 10px; }
        QTabBar::tab {
            background-color: #FFFFFF;
            color: #374151;
            border: 1px solid #E5E7EB;
            border-radius: 16px;
            padding: 8px 22px;
            min-width: 85px;
            margin-right: 8px;
            font-size: 14px;
            font-weight: 600;
        }
        QTabBar::tab:selected { background-color: #0D6955; color: #FFFFFF; border: 1px solid #0D6955; }

        /* таблица операций */
        QTableWidget {
            background-color: #FFFFFF;
            border: 1px solid #E5E7EB;
            border-radius: 12px;
            gridline-color: #F3F4F6;
            font-size: 14px;
            color: #111827;
            padding: 8px;
            outline: 0;
        }
        QHeaderView::section {
            background-color: transparent;
            color: #6B7280;
            border: none;
            border-bottom: 1px solid #E5E7EB;
            padding: 10px 14px;
            font-size: 13px;
            font-weight: bold;
            text-align: left;
        }
        QTableWidget::item { border-bottom: 1px solid #F3F4F6; padding: 4px 14px; }
        QTableWidget::item:selected { background-color: #E6F0ED; color: #0D6955; }
    )");

    ui->stackedWidget->setCurrentWidget(ui->page_2);
    ui->Password->setEchoMode(QLineEdit::Password);

    // сумма в виде "1 500 ₸"
    auto formatMoney = [](double val) {
        return QLocale(QLocale::Russian).toString(qRound64(val)) + " ₸";
    };

    // подпись + поле ввода
    auto makeInput = [](QVBoxLayout *parent, const QString &labelText, const QString &defaultVal) {
        QLabel *lbl = new QLabel(labelText);
        lbl->setStyleSheet("font-weight: 600; color: #374151; font-size: 13px; margin-top: 4px;");
        QLineEdit *edit = new QLineEdit(defaultVal);
        edit->setMinimumHeight(36);
        parent->addWidget(lbl);
        parent->addWidget(edit);
        return edit;
    };

    // курс валют к тенге (за 1 единицу), значения можно менять
    QMap<QString, double> rates = {
        {"KZT", 1.0}, {"USD", 480.0}, {"EUR", 560.0}, {"RUB", 5.9}, {"CNY", 66.0}
    };
    QStringList currencies = {"USD", "EUR", "RUB", "CNY"};

    // стек страниц вместо старого widget
    QStackedWidget *contentStack = new QStackedWidget(ui->mainPage);
    if (ui->mainPage->layout()) {
        delete ui->mainPage->layout()->replaceWidget(ui->widget, contentStack);
    }

    // главная страница: курсы валют и заголовок над таблицей
    if (QVBoxLayout *homeLayout = qobject_cast<QVBoxLayout*>(ui->widget->layout())) {
        int tableIndex = homeLayout->indexOf(ui->tableWidget);
        if (tableIndex != -1) {
            QLabel *ratesHeader = new QLabel("Курс валют");
            ratesHeader->setObjectName("sectionTitle");

            QWidget *ratesRow = new QWidget();
            QHBoxLayout *ratesLayout = new QHBoxLayout(ratesRow);
            ratesLayout->setContentsMargins(0, 0, 0, 0);
            ratesLayout->setSpacing(12);

            for (const QString &code : currencies) {
                QFrame *card = new QFrame();
                card->setObjectName("whiteCard");
                QVBoxLayout *cardLayout = new QVBoxLayout(card);
                cardLayout->setContentsMargins(0, 0, 0, 0);
                cardLayout->setSpacing(2);

                QLabel *codeLbl = new QLabel(code);
                codeLbl->setStyleSheet("font-size: 13px; color: #6B7280;");
                QLabel *rateLbl = new QLabel(QLocale(QLocale::Russian).toString(rates.value(code), 'f', 2) + " ₸");
                rateLbl->setStyleSheet("font-size: 18px; font-weight: bold; color: #111827;");

                cardLayout->addWidget(codeLbl);
                cardLayout->addWidget(rateLbl);
                ratesLayout->addWidget(card);
            }

            QLabel *historyHeader = new QLabel("История операций");
            historyHeader->setObjectName("sectionTitle");

            homeLayout->insertWidget(tableIndex, ratesHeader);
            homeLayout->insertWidget(tableIndex + 1, ratesRow);
            homeLayout->insertWidget(tableIndex + 2, historyHeader);
        }
    }

    // текущий баланс счёта
    double *currentBalance = new double(250000.0);

    // подпись с балансом на главной (последний label в карточке)
    QLabel *balanceLabel = nullptr;
    if (QFrame *card = ui->widget->findChild<QFrame*>("balanceCard")) {
        QList<QLabel*> labels = card->findChildren<QLabel*>();
        if (!labels.isEmpty()) {
            balanceLabel = labels.last();
            balanceLabel->setText("Общий баланс: " + formatMoney(*currentBalance));
        }
    }

    // таблица истории
    ui->tableWidget->setColumnCount(4);
    ui->tableWidget->setHorizontalHeaderLabels({"Операция", "Категория", "Дата", "Сумма"});
    ui->tableWidget->verticalHeader()->setVisible(false);
    ui->tableWidget->verticalHeader()->setDefaultSectionSize(48);
    ui->tableWidget->setWordWrap(true);
    ui->tableWidget->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui->tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);

    QHeaderView *header = ui->tableWidget->horizontalHeader();
    header->setMinimumSectionSize(110);
    header->setSectionResizeMode(0, QHeaderView::Stretch);
    header->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(3, QHeaderView::ResizeToContents);

    // добавляет строку в таблицу (row = 0 - наверх)
    auto insertRow = [this](int row, const QString &name, const QString &cat,
                            const QString &date, const QString &amount, bool isIncome) {
        ui->tableWidget->insertRow(row);

        QTableWidgetItem *nameItem = new QTableWidgetItem(name);
        QFont boldFont = nameItem->font();
        boldFont.setBold(true);
        nameItem->setFont(boldFont);

        QTableWidgetItem *catItem = new QTableWidgetItem(cat);
        catItem->setForeground(QColor(0x6B7280));

        QTableWidgetItem *dateItem = new QTableWidgetItem(date);
        dateItem->setForeground(QColor(0x6B7280));

        QTableWidgetItem *amt = new QTableWidgetItem(amount);
        amt->setFont(boldFont);
        amt->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        if (isIncome)
            amt->setForeground(QColor(0x0D6955));

        ui->tableWidget->setItem(row, 0, nameItem);
        ui->tableWidget->setItem(row, 1, catItem);
        ui->tableWidget->setItem(row, 2, dateItem);
        ui->tableWidget->setItem(row, 3, amt);
    };

    insertRow(0, "Кофейня «Лист»", "Кафе", "12 нояб.", "- 1 800 ₸", false);
    insertRow(1, "Зарплата", "Поступление", "10 нояб.", "+ 320 000 ₸", true);
    insertRow(2, "Маркет «Рядом»", "Продукты", "9 нояб.", "- 14 500 ₸", false);
    insertRow(3, "Интернет и связь", "Платежи", "7 нояб.", "- 6 900 ₸", false);

    // страница калькуляторов
    QWidget *calcPage = new QWidget();
    QVBoxLayout *calcLayout = new QVBoxLayout(calcPage);
    calcLayout->setContentsMargins(24, 24, 24, 24);
    calcLayout->setSpacing(16);

    QLabel *calcTitle = new QLabel("Финансовые калькуляторы");
    calcTitle->setObjectName("pageTitle");
    QTabWidget *calcTabs = new QTabWidget();

    calcLayout->addWidget(calcTitle);
    calcLayout->addWidget(calcTabs);

    // вкладка "Ипотека"
    {
        QWidget *tab = new QWidget();
        QHBoxLayout *row = new QHBoxLayout(tab);
        row->setContentsMargins(0, 8, 0, 0);
        row->setSpacing(20);

        QFrame *leftCard = new QFrame();
        leftCard->setObjectName("whiteCard");
        QVBoxLayout *form = new QVBoxLayout(leftCard);
        form->setContentsMargins(0, 0, 0, 0);
        form->setSpacing(6);

        QLineEdit *priceEdit = makeInput(form, "Стоимость недвижимости (₸)", "25000000");
        QLineEdit *downEdit  = makeInput(form, "Первоначальный взнос (₸)", "5000000");
        QLineEdit *yearsEdit = makeInput(form, "Срок (лет)", "15");
        QLineEdit *rateEdit  = makeInput(form, "Ставка (% годовых)", "14.5");

        QPushButton *btn = new QPushButton("Рассчитать");
        btn->setObjectName("calcActionBtn");
        form->addSpacing(12);
        form->addWidget(btn);
        form->addStretch();

        QFrame *rightCard = new QFrame();
        rightCard->setObjectName("balanceCard");
        QVBoxLayout *res = new QVBoxLayout(rightCard);
        res->setContentsMargins(0, 0, 0, 0);
        res->setSpacing(10);

        QLabel *sub = new QLabel("Ежемесячный платёж");
        sub->setObjectName("balanceSubtitle");
        QLabel *mainRes = new QLabel("—");
        mainRes->setObjectName("balanceAmount");
        mainRes->setWordWrap(true);
        QLabel *details = new QLabel("");
        details->setObjectName("calcDetailLabel");
        details->setWordWrap(true);

        res->addWidget(sub);
        res->addWidget(mainRes);
        res->addSpacing(8);
        res->addWidget(details);
        res->addStretch();

        row->addWidget(leftCard, 3);
        row->addWidget(rightCard, 2);

        auto calc = [=]() {
            bool ok1, ok2, ok3, ok4;
            double price = priceEdit->text().toDouble(&ok1);
            double down  = downEdit->text().toDouble(&ok2);
            int years    = yearsEdit->text().toInt(&ok3);
            double rate  = rateEdit->text().toDouble(&ok4);
            if (!ok1 || !ok2 || !ok3 || !ok4 || price <= down || years <= 0 || rate < 0) {
                QMessageBox::warning(this, "Ошибка", "Проверьте корректность введённых чисел.");
                return;
            }

            double loan = price - down;
            int months = years * 12;
            double r = rate / 12.0 / 100.0;
            double monthly = (r > 0) ? loan * (r * std::pow(1 + r, months)) / (std::pow(1 + r, months) - 1) : loan / months;
            mainRes->setText(formatMoney(monthly));
            details->setText("Сумма кредита: " + formatMoney(loan) +
                             "\nПереплата: " + formatMoney(monthly * months - loan));
        };
        connect(btn, &QPushButton::clicked, this, calc);
        calc();
        calcTabs->addTab(tab, "Ипотека");
    }

    // вкладка "Кредит"
    {
        QWidget *tab = new QWidget();
        QHBoxLayout *row = new QHBoxLayout(tab);
        row->setContentsMargins(0, 8, 0, 0);
        row->setSpacing(20);

        QFrame *leftCard = new QFrame();
        leftCard->setObjectName("whiteCard");
        QVBoxLayout *form = new QVBoxLayout(leftCard);
        form->setContentsMargins(0, 0, 0, 0);
        form->setSpacing(6);

        QLineEdit *sumEdit    = makeInput(form, "Сумма кредита (₸)", "1500000");
        QLineEdit *monthsEdit = makeInput(form, "Срок (месяцев)", "24");
        QLineEdit *rateEdit   = makeInput(form, "Ставка (% годовых)", "18.5");

        QPushButton *btn = new QPushButton("Рассчитать");
        btn->setObjectName("calcActionBtn");
        form->addSpacing(12);
        form->addWidget(btn);
        form->addStretch();

        QFrame *rightCard = new QFrame();
        rightCard->setObjectName("balanceCard");
        QVBoxLayout *res = new QVBoxLayout(rightCard);
        res->setContentsMargins(0, 0, 0, 0);
        res->setSpacing(10);

        QLabel *sub = new QLabel("Ежемесячный платёж");
        sub->setObjectName("balanceSubtitle");
        QLabel *mainRes = new QLabel("—");
        mainRes->setObjectName("balanceAmount");
        mainRes->setWordWrap(true);
        QLabel *details = new QLabel("");
        details->setObjectName("calcDetailLabel");
        details->setWordWrap(true);

        res->addWidget(sub);
        res->addWidget(mainRes);
        res->addSpacing(8);
        res->addWidget(details);
        res->addStretch();

        row->addWidget(leftCard, 3);
        row->addWidget(rightCard, 2);

        auto calc = [=]() {
            bool ok1, ok2, ok3;
            double loan = sumEdit->text().toDouble(&ok1);
            int months  = monthsEdit->text().toInt(&ok2);
            double rate = rateEdit->text().toDouble(&ok3);
            if (!ok1 || !ok2 || !ok3 || loan <= 0 || months <= 0 || rate < 0) {
                QMessageBox::warning(this, "Ошибка", "Проверьте корректность введённых чисел.");
                return;
            }

            double r = rate / 12.0 / 100.0;
            double monthly = (r > 0) ? loan * (r * std::pow(1 + r, months)) / (std::pow(1 + r, months) - 1) : loan / months;
            double total = monthly * months;
            mainRes->setText(formatMoney(monthly));
            details->setText("Переплата: " + formatMoney(total - loan) +
                             "\nОбщая выплата: " + formatMoney(total));
        };
        connect(btn, &QPushButton::clicked, this, calc);
        calc();
        calcTabs->addTab(tab, "Кредит");
    }

    // вкладка "Вклад"
    {
        QWidget *tab = new QWidget();
        QHBoxLayout *row = new QHBoxLayout(tab);
        row->setContentsMargins(0, 8, 0, 0);
        row->setSpacing(20);

        QFrame *leftCard = new QFrame();
        leftCard->setObjectName("whiteCard");
        QVBoxLayout *form = new QVBoxLayout(leftCard);
        form->setContentsMargins(0, 0, 0, 0);
        form->setSpacing(6);

        QLineEdit *sumEdit    = makeInput(form, "Сумма вклада (₸)", "1000000");
        QLineEdit *monthsEdit = makeInput(form, "Срок (месяцев)", "12");
        QLineEdit *rateEdit   = makeInput(form, "Ставка (% годовых)", "15.0");

        QPushButton *btn = new QPushButton("Рассчитать");
        btn->setObjectName("calcActionBtn");
        form->addSpacing(12);
        form->addWidget(btn);
        form->addStretch();

        QFrame *rightCard = new QFrame();
        rightCard->setObjectName("balanceCard");
        QVBoxLayout *res = new QVBoxLayout(rightCard);
        res->setContentsMargins(0, 0, 0, 0);
        res->setSpacing(10);

        QLabel *sub = new QLabel("Сумма в конце срока");
        sub->setObjectName("balanceSubtitle");
        QLabel *mainRes = new QLabel("—");
        mainRes->setObjectName("balanceAmount");
        mainRes->setWordWrap(true);
        QLabel *details = new QLabel("");
        details->setObjectName("calcDetailLabel");
        details->setWordWrap(true);

        res->addWidget(sub);
        res->addWidget(mainRes);
        res->addSpacing(8);
        res->addWidget(details);
        res->addStretch();

        row->addWidget(leftCard, 3);
        row->addWidget(rightCard, 2);

        auto calc = [=]() {
            bool ok1, ok2, ok3;
            double start = sumEdit->text().toDouble(&ok1);
            int months   = monthsEdit->text().toInt(&ok2);
            double rate  = rateEdit->text().toDouble(&ok3);
            if (!ok1 || !ok2 || !ok3 || start <= 0 || months <= 0 || rate < 0) {
                QMessageBox::warning(this, "Ошибка", "Проверьте корректность введённых чисел.");
                return;
            }

            double total = start * std::pow(1.0 + (rate / 100.0) / 12.0, months);
            mainRes->setText(formatMoney(total));
            details->setText("Начисленные проценты: + " + formatMoney(total - start));
        };
        connect(btn, &QPushButton::clicked, this, calc);
        calc();
        calcTabs->addTab(tab, "Вклад");
    }

    // вкладка "Валюта"
    {
        QWidget *tab = new QWidget();
        QHBoxLayout *row = new QHBoxLayout(tab);
        row->setContentsMargins(0, 8, 0, 0);
        row->setSpacing(20);

        QFrame *leftCard = new QFrame();
        leftCard->setObjectName("whiteCard");
        QVBoxLayout *form = new QVBoxLayout(leftCard);
        form->setContentsMargins(0, 0, 0, 0);
        form->setSpacing(6);

        QLineEdit *sumEdit = makeInput(form, "Сумма", "100");

        QLabel *fromLbl = new QLabel("Из валюты");
        fromLbl->setStyleSheet("font-weight: 600; color: #374151; font-size: 13px; margin-top: 4px;");
        QComboBox *fromBox = new QComboBox();
        fromBox->setMinimumHeight(36);
        fromBox->addItem("KZT");
        fromBox->addItems(currencies);
        fromBox->setCurrentText("USD");

        QLabel *toLbl = new QLabel("В валюту");
        toLbl->setStyleSheet("font-weight: 600; color: #374151; font-size: 13px; margin-top: 4px;");
        QComboBox *toBox = new QComboBox();
        toBox->setMinimumHeight(36);
        toBox->addItem("KZT");
        toBox->addItems(currencies);
        toBox->setCurrentText("KZT");

        form->addWidget(fromLbl);
        form->addWidget(fromBox);
        form->addWidget(toLbl);
        form->addWidget(toBox);

        QPushButton *btn = new QPushButton("Рассчитать");
        btn->setObjectName("calcActionBtn");
        form->addSpacing(12);
        form->addWidget(btn);
        form->addStretch();

        QFrame *rightCard = new QFrame();
        rightCard->setObjectName("balanceCard");
        QVBoxLayout *res = new QVBoxLayout(rightCard);
        res->setContentsMargins(0, 0, 0, 0);
        res->setSpacing(10);

        QLabel *sub = new QLabel("Результат обмена");
        sub->setObjectName("balanceSubtitle");
        QLabel *mainRes = new QLabel("—");
        mainRes->setObjectName("balanceAmount");
        mainRes->setWordWrap(true);
        QLabel *details = new QLabel("");
        details->setObjectName("calcDetailLabel");
        details->setWordWrap(true);

        res->addWidget(sub);
        res->addWidget(mainRes);
        res->addSpacing(8);
        res->addWidget(details);
        res->addStretch();

        row->addWidget(leftCard, 3);
        row->addWidget(rightCard, 2);

        auto calc = [=]() {
            bool ok;
            double sum = sumEdit->text().toDouble(&ok);
            if (!ok || sum <= 0) {
                QMessageBox::warning(this, "Ошибка", "Проверьте корректность введённых чисел.");
                return;
            }

            QString from = fromBox->currentText();
            QString to = toBox->currentText();
            double rate = rates.value(from) / rates.value(to);

            QLocale ru(QLocale::Russian);
            mainRes->setText(ru.toString(sum * rate, 'f', 2) + " " + to);
            details->setText("Курс: 1 " + from + " = " + ru.toString(rate, 'f', rate < 1 ? 4 : 2) + " " + to);
        };
        connect(btn, &QPushButton::clicked, this, calc);
        calc();
        calcTabs->addTab(tab, "Валюта");
    }

    // страница переводов
    QWidget *transferPage = new QWidget();
    QVBoxLayout *transferLayout = new QVBoxLayout(transferPage);
    transferLayout->setContentsMargins(24, 24, 24, 24);
    transferLayout->setSpacing(16);

    QLabel *transferTitle = new QLabel("Перевод средств");
    transferTitle->setObjectName("pageTitle");
    transferLayout->addWidget(transferTitle);

    QHBoxLayout *transferRow = new QHBoxLayout();
    transferRow->setSpacing(20);

    // форма перевода
    QFrame *transferFormCard = new QFrame();
    transferFormCard->setObjectName("whiteCard");
    QVBoxLayout *tForm = new QVBoxLayout(transferFormCard);
    tForm->setContentsMargins(0, 0, 0, 0);
    tForm->setSpacing(8);

    QLineEdit *recipientEdit = makeInput(tForm, "Получатель (имя или номер карты)", "");
    QLineEdit *amountEdit    = makeInput(tForm, "Сумма перевода (₸)", "");
    QLineEdit *commentEdit   = makeInput(tForm, "Комментарий к переводу", "");

    QPushButton *sendBtn = new QPushButton("Перевести");
    sendBtn->setObjectName("calcActionBtn");
    tForm->addSpacing(12);
    tForm->addWidget(sendBtn);
    tForm->addStretch();

    // зелёная карточка с остатком
    QFrame *transferInfoCard = new QFrame();
    transferInfoCard->setObjectName("balanceCard");
    QVBoxLayout *tInfo = new QVBoxLayout(transferInfoCard);
    tInfo->setContentsMargins(0, 0, 0, 0);
    tInfo->setSpacing(10);

    QLabel *tSub = new QLabel("Доступно для перевода");
    tSub->setObjectName("balanceSubtitle");
    QLabel *tAvailVal = new QLabel(formatMoney(*currentBalance));
    tAvailVal->setObjectName("balanceAmount");
    QLabel *tHint = new QLabel("Комиссия банка: 0 ₸\nПеревод зачисляется мгновенно.");
    tHint->setObjectName("calcDetailLabel");
    tHint->setWordWrap(true);

    tInfo->addWidget(tSub);
    tInfo->addWidget(tAvailVal);
    tInfo->addSpacing(8);
    tInfo->addWidget(tHint);
    tInfo->addStretch();

    transferRow->addWidget(transferFormCard, 3);
    transferRow->addWidget(transferInfoCard, 2);
    transferLayout->addLayout(transferRow);
    transferLayout->addStretch();

    // страница счетов
    QWidget *accountsPage = new QWidget();
    QVBoxLayout *accountsLayout = new QVBoxLayout(accountsPage);
    accountsLayout->setContentsMargins(24, 24, 24, 24);
    accountsLayout->setSpacing(16);

    QLabel *accountsTitle = new QLabel("Мои счета");
    accountsTitle->setObjectName("pageTitle");
    accountsLayout->addWidget(accountsTitle);

    // зелёная карточка с общей суммой
    QFrame *totalCard = new QFrame();
    totalCard->setObjectName("balanceCard");
    QVBoxLayout *totalLayout = new QVBoxLayout(totalCard);
    totalLayout->setContentsMargins(0, 0, 0, 0);
    totalLayout->setSpacing(10);

    QLabel *totalSub = new QLabel("Всего на счетах");
    totalSub->setObjectName("balanceSubtitle");
    QLabel *totalVal = new QLabel();
    totalVal->setObjectName("balanceAmount");
    totalLayout->addWidget(totalSub);
    totalLayout->addWidget(totalVal);
    accountsLayout->addWidget(totalCard);

    double savings = 480000.0;
    double deposit = 1000000.0;

    auto addAccount = [accountsLayout](const QString &name, const QString &desc) {
        QFrame *card = new QFrame();
        card->setObjectName("whiteCard");
        QHBoxLayout *cardLayout = new QHBoxLayout(card);
        cardLayout->setContentsMargins(0, 0, 0, 0);

        QVBoxLayout *textLayout = new QVBoxLayout();
        textLayout->setSpacing(2);
        QLabel *nameLbl = new QLabel(name);
        nameLbl->setStyleSheet("font-size: 16px; font-weight: bold; color: #111827;");
        QLabel *descLbl = new QLabel(desc);
        descLbl->setStyleSheet("font-size: 13px; color: #6B7280;");
        textLayout->addWidget(nameLbl);
        textLayout->addWidget(descLbl);

        QLabel *amountLbl = new QLabel();
        amountLbl->setStyleSheet("font-size: 20px; font-weight: bold; color: #0D6955;");

        cardLayout->addLayout(textLayout);
        cardLayout->addStretch();
        cardLayout->addWidget(amountLbl);
        accountsLayout->addWidget(card);
        return amountLbl;
    };

    QLabel *mainAmount    = addAccount("Основной счёт", "Для ежедневных расходов");
    QLabel *savingsAmount = addAccount("Накопительный счёт", "Ставка 12% годовых");
    QLabel *depositAmount = addAccount("Депозит", "Ставка 15% годовых, срок 12 месяцев");
    accountsLayout->addStretch();

    auto updateAccounts = [=]() {
        mainAmount->setText(formatMoney(*currentBalance));
        savingsAmount->setText(formatMoney(savings));
        depositAmount->setText(formatMoney(deposit));
        totalVal->setText(formatMoney(*currentBalance + savings + deposit));
    };
    updateAccounts();

    // страница "About Us" (О программе)
    QWidget *aboutPage = new QWidget();
    QVBoxLayout *aboutOuterLayout = new QVBoxLayout(aboutPage);
    aboutOuterLayout->setContentsMargins(24, 24, 24, 24);
    aboutOuterLayout->setSpacing(16);

    QLabel *aboutTitle = new QLabel("О программе (About Us)");
    aboutTitle->setObjectName("pageTitle");
    aboutOuterLayout->addWidget(aboutTitle);

    QScrollArea *aboutScroll = new QScrollArea();
    aboutScroll->setWidgetResizable(true);
    aboutScroll->setFrameShape(QFrame::NoFrame);
    aboutScroll->setStyleSheet("QScrollArea { background: transparent; border: none; }");

    QWidget *aboutContent = new QWidget();
    aboutContent->setObjectName("aboutContent");
    aboutContent->setStyleSheet("QWidget#aboutContent { background: transparent; }");
    QVBoxLayout *aboutLayout = new QVBoxLayout(aboutContent);
    aboutLayout->setContentsMargins(0, 0, 8, 8);
    aboutLayout->setSpacing(14);

    // зелёная карточка с темой курсовой
    QFrame *aboutHeroCard = new QFrame();
    aboutHeroCard->setObjectName("balanceCard");
    aboutHeroCard->setStyleSheet("QFrame#balanceCard { background-color: #0D6955; border-radius: 16px; padding: 24px; }");
    QVBoxLayout *heroLayout = new QVBoxLayout(aboutHeroCard);
    heroLayout->setContentsMargins(0, 0, 0, 0);
    heroLayout->setSpacing(8);

    QLabel *heroSub = new QLabel("Курсовой проект • Объектно-ориентированное программирование I");
    heroSub->setObjectName("balanceSubtitle");

    QLabel *heroTopic = new QLabel("«Разработка приложения для работы с банковскими счетами»");
    heroTopic->setStyleSheet("color: #FFFFFF; font-size: 20px; font-weight: bold;");
    heroTopic->setWordWrap(true);

    QLabel *heroDesc = new QLabel(
        "Автономный клиентский банковский терминал на C++17 и Qt 6: авторизация, "
        "учёт баланса и мультивалютных счетов, курсы валют, лента транзакций, переводы и финансовые калькуляторы."
        );
    heroDesc->setObjectName("calcDetailLabel");
    heroDesc->setWordWrap(true);

    heroLayout->addWidget(heroSub);
    heroLayout->addWidget(heroTopic);
    heroLayout->addWidget(heroDesc);
    aboutLayout->addWidget(aboutHeroCard);

    auto addAboutCard = [aboutLayout](const QString &title, const QString &text) {
        QFrame *card = new QFrame();
        card->setObjectName("whiteCard");
        QVBoxLayout *cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(0, 0, 0, 0);
        cardLayout->setSpacing(6);

        QLabel *tLbl = new QLabel(title);
        tLbl->setStyleSheet("font-size: 16px; font-weight: bold; color: #0D6955;");
        tLbl->setWordWrap(true);

        QLabel *bLbl = new QLabel(text);
        bLbl->setStyleSheet("font-size: 14px; color: #374151;");
        bLbl->setWordWrap(true);
        bLbl->setTextInteractionFlags(Qt::TextSelectableByMouse);

        cardLayout->addWidget(tLbl);
        cardLayout->addWidget(bLbl);
        aboutLayout->addWidget(card);
    };

    addAboutCard(
        "1. Цель курсовой работы",
        "Проектирование и разработка настольного приложения для работы с банковскими счетами на языке C++ "
        "с применением фреймворка Qt 6, обеспечивающего защищённый вход в личный кабинет, отображение текущего баланса, "
        "счетов и ленты транзакций, выполнение переводов с проверкой остатка, а также расчёт ипотеки, кредита, вклада и конвертации валют."
        );

    addAboutCard(
        "2. Задачи проекта",
        "• Изучить предметную область дистанционного банковского обслуживания и определить функции клиентского приложения.\n"
        "• Сравнить среды разработки графических программ на C++ и обосновать выбор Qt 6 с системой сборки CMake.\n"
        "• Подобрать математические формулы аннуитетных платежей, капитализации процентов и кросс-курсов валют.\n"
        "• Спроектировать пользовательский интерфейс в Qt Designer с оформлением через таблицы стилей QSS.\n"
        "• Реализовать программную логику всех разделов и протестировать приложение на штатных и ошибочных сценариях ввода."
        );

    addAboutCard(
        "3. Актуальность",
        "По статистике Национального Банка Республики Казахстан, свыше 86% безналичных платежей и переводов "
        "физические лица выполняют через сервисы дистанционного банковского обслуживания. Пользователю важно в одном окне "
        "видеть остаток средств, курсы валют, историю операций и иметь быстрый доступ к переводам и расчётам. "
        "Применение компилируемого языка C++ и фреймворка Qt 6 обеспечивает быстрый отклик интерфейса без тяжёлых виртуальных машин."
        );

    addAboutCard(
        "4. Объект и предмет исследования",
        "• Объект исследования: процессы учёта денежных средств на банковских счетах физического лица, "
        "проведения безналичных переводов и предварительного расчёта кредитно-депозитных и валютных операций.\n"
        "• Предмет исследования: методы объектно-ориентированного программирования на языке C++, механизм сигналов и слотов, "
        "ассоциативные контейнеры (QMap) и виджеты библиотеки Qt Widgets."
        );

    addAboutCard(
        "Технологический стек и авторство",
        "Стек разработки: C++17, Qt 6 Widgets, Qt Designer, QSS, CMake.\n"
        "Разработал: студент 2 курса ОП 6В06104 «Информационные системы», КУ им. Ш. Уалиханова, 2026 г."
        );

    aboutLayout->addStretch();
    aboutScroll->setWidget(aboutContent);
    aboutOuterLayout->addWidget(aboutScroll);

    // кнопка "Счета" в боковом меню, под "Переводами"
    QPushButton *btnAccounts = new QPushButton("Счета", ui->frame);
    if (QVBoxLayout *menuLayout = qobject_cast<QVBoxLayout*>(ui->frame->layout())) {
        menuLayout->insertWidget(menuLayout->indexOf(ui->btnTransfers) + 1, btnAccounts);
    }

    // 0 - главная, 1 - калькуляторы, 2 - переводы, 3 - счета, 4 - about us
    contentStack->addWidget(ui->widget);
    contentStack->addWidget(calcPage);
    contentStack->addWidget(transferPage);
    contentStack->addWidget(accountsPage);
    contentStack->addWidget(aboutPage);

    // подсветка активной кнопки меню
    auto setActiveMenu = [this, btnAccounts](QPushButton *activeBtn) {
        for (QPushButton *btn : {ui->btnHome, ui->btnCalc, ui->btnTransfers, btnAccounts, ui->btnAbout}) {
            btn->setProperty("active", btn == activeBtn);
            btn->style()->unpolish(btn);
            btn->style()->polish(btn);
        }
    };

    contentStack->setCurrentIndex(0);
    setActiveMenu(ui->btnHome);

    connect(ui->btnHome, &QPushButton::clicked, this, [=]() {
        contentStack->setCurrentIndex(0);
        setActiveMenu(ui->btnHome);
    });
    connect(ui->btnCalc, &QPushButton::clicked, this, [=]() {
        contentStack->setCurrentIndex(1);
        setActiveMenu(ui->btnCalc);
    });
    connect(ui->btnTransfers, &QPushButton::clicked, this, [=]() {
        tAvailVal->setText(formatMoney(*currentBalance));
        contentStack->setCurrentIndex(2);
        setActiveMenu(ui->btnTransfers);
    });
    connect(btnAccounts, &QPushButton::clicked, this, [=]() {
        updateAccounts();
        contentStack->setCurrentIndex(3);
        setActiveMenu(btnAccounts);
    });
    connect(ui->btnAbout, &QPushButton::clicked, this, [=]() {
        contentStack->setCurrentIndex(4);
        setActiveMenu(ui->btnAbout);
    });

    // нажатие на "Перевести"
    connect(sendBtn, &QPushButton::clicked, this, [=]() {
        QString recipient = recipientEdit->text().trimmed();
        bool ok = false;
        double sum = amountEdit->text().toDouble(&ok);

        if (recipient.isEmpty()) {
            QMessageBox::warning(this, "Ошибка", "Укажите получателя перевода!");
            return;
        }
        if (!ok || sum <= 0) {
            QMessageBox::warning(this, "Ошибка", "Введите корректную сумму больше 0 ₸!");
            return;
        }
        if (sum > *currentBalance) {
            QMessageBox::warning(this, "Недостаточно средств", "На счёте недостаточно средств для этого перевода.");
            return;
        }

        // списываем деньги и обновляем надписи с балансом
        *currentBalance -= sum;
        if (balanceLabel)
            balanceLabel->setText("Общий баланс: " + formatMoney(*currentBalance));
        tAvailVal->setText(formatMoney(*currentBalance));

        // запись в историю
        QString opName = "Перевод: " + recipient;
        if (!commentEdit->text().trimmed().isEmpty())
            opName += " (" + commentEdit->text().trimmed() + ")";
        insertRow(0, opName, "Переводы", "Сегодня", "- " + formatMoney(sum), false);

        QMessageBox::information(this, "Перевод выполнен",
                                 "Перевод на сумму " + formatMoney(sum) + " получателю «" + recipient + "» выполнен.\n"
                                                                                                        "Остаток на счёте: " + formatMoney(*currentBalance));

        amountEdit->clear();
        commentEdit->clear();
        ui->btnHome->click();
    });
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_Button_clicked()
{
    QString login = ui->Login->text().trimmed();
    QString pass  = ui->Password->text();

    if (login.isEmpty() || pass.isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Заполните логин и пароль!");
        return;
    }

    static const QMap<QString, QString> users = {
        {"admin", "1234"},
        {"danial", "qwerty"}
    };

    if (!users.contains(login) || users.value(login) != pass) {
        QMessageBox::critical(this, "Доступ запрещён", "Неверный логин или пароль!");
        ui->Password->clear();
        ui->Password->setFocus();
        return;
    }

    ui->btnHome->click();
    ui->stackedWidget->setCurrentWidget(ui->mainPage);
}

void MainWindow::on_btnLogout_clicked()
{
    ui->Password->clear();
    ui->stackedWidget->setCurrentWidget(ui->page_2);
}