#pragma once

#include <QLabel>
#include <QLineEdit>
#include <QTextEdit>
#include <QToolButton>
#include <QWidget>

#include "core/SecureString.h"

class EntryDetailWidget : public QWidget {
    Q_OBJECT

public:
    explicit EntryDetailWidget(QWidget *parent = nullptr);

    void setDetails(const QString &title, const SecureString &username,
                    const SecureString &password, const SecureString &notes);
    void clearDetails();

signals:
    void copiedToClipboard();

private:
    void updatePasswordDisplay();

    QLabel *titleValue_ = nullptr;
    QLineEdit *usernameValue_ = nullptr;
    QLineEdit *passwordValue_ = nullptr;
    
    QToolButton *copyUsernameButton_ = nullptr;
    QToolButton *copyPasswordButton_ = nullptr;
    QToolButton *togglePasswordButton_ = nullptr;
    QTextEdit *notesValue_ = nullptr;
    QToolButton *copyNotesButton_ = nullptr;
    
    SecureString username_;
    SecureString password_;
    SecureString notes_;
    
    bool passwordVisible_ = false;
};