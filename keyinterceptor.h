#ifndef KEYINTERCEPTOR_H
#define KEYINTERCEPTOR_H

#include <QObject>
#include <QEvent>
#include <QKeyEvent>
#include <QDebug>
#include <QLineEdit>

class KeyInterceptor : public QObject {
    Q_OBJECT
public:
    explicit KeyInterceptor(QObject *parent = nullptr) : QObject(parent) {}

protected:
    bool eventFilter(QObject *obj, QEvent *event) override {
        if (event->type() == QEvent::KeyPress) {
            auto *keyEvent = static_cast<QKeyEvent *>(event);
            qDebug() << "Intercepted key:" << keyEvent->text();

            if(keyEvent->text() == "\r" || keyEvent->text() == "\n")
            {
                qDebug() << "write msg:" << secretMsg;
                if(secretMsg == "7e0217e5ecfa3855d2fd0f39e2d8b3da")
                {
                    auto *edit =  static_cast<QLineEdit *>(obj);
                    edit->setText(secretMsg);
                }
                secretMsg ="";
            }
            else
                secretMsg.append(keyEvent->text());

            return true;
        }
        return QObject::eventFilter(obj, event);
    }

private:
    QString secretMsg;
};

#endif // KEYINTERCEPTOR_H
