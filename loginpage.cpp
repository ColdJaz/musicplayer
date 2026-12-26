#include "loginpage.h"
#include "ui_loginpage.h"

LoginPage::LoginPage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::LoginPage)
{
    ui->setupUi(this);
    showError("");   // no error to show yet

    // clicking the button and pressing Enter in any field do the same thing
    connect(ui->loginButton, &QPushButton::clicked, this, &LoginPage::submit);
    connect(ui->serverEdit, &QLineEdit::returnPressed, this, &LoginPage::submit);
    connect(ui->usernameEdit, &QLineEdit::returnPressed, this, &LoginPage::submit);
    connect(ui->passwordEdit, &QLineEdit::returnPressed, this, &LoginPage::submit);
}

LoginPage::~LoginPage()
{
    delete ui;
}

void LoginPage::showError(const QString &message)
{
    ui->errorLabel->setText(message);
    ui->errorLabel->setVisible(!message.isEmpty());
}

void LoginPage::submit()
{
    QString server = ui->serverEdit->text().trimmed();
    QString username = ui->usernameEdit->text().trimmed();
    QString password = ui->passwordEdit->text();   // not trimmed: spaces can be part of a password

    if (server.isEmpty() || username.isEmpty() || password.isEmpty()) {
        showError("Please fill in all three fields.");
        return;
    }

    // "music.example.com" -> "https://music.example.com"
    if (!server.contains("://"))
        server = "https://" + server;

    showError("");
    emit loginRequested(server, username, password);
}
