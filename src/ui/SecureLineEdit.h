#pragma once

#include <QLineEdit>
#include <QAction>

#include "core/SecureString.h"

class SecureLineEdit : public QLineEdit {
    Q_OBJECT

public:
    explicit SecureLineEdit(QWidget *parent = nullptr);

    SecureString takeSecureText();
    void clearSecure();
    void setSecureText(const SecureString &text);

protected:
    void keyPressEvent(QKeyEvent *event) override;

private:
    void updateDisplayText();
    
    SecureString secureText_;
    QAction *toggleViewAction_ = nullptr;
};