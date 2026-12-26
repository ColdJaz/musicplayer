#ifndef LOGINPAGE_H
#define LOGINPAGE_H

#include <QWidget>
#include <QString>

QT_BEGIN_NAMESPACE
namespace Ui {
class LoginPage;
}
QT_END_NAMESPACE

// The first page of the app. It only collects what the user types and
// announces it with a signal. It knows nothing about Navidrome itself.
class LoginPage : public QWidget
{
    Q_OBJECT

public:
    explicit LoginPage(QWidget *parent = nullptr);
    ~LoginPage() override;

    void showError(const QString &message);   // an empty message hides the error line

signals:
    void loginRequested(const QString &serverUrl, const QString &username, const QString &password);

private slots:
    void submit();

private:
    Ui::LoginPage *ui;
};

#endif // LOGINPAGE_H
