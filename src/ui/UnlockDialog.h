#pragma once

#include <QDialog>
#include <QLineEdit>
#include <QToolButton>
#include <QPushButton>

#include "core/SecureString.h"
#include "ui/SecureLineEdit.h"

class UnlockDialog : public QDialog
{
    Q_OBJECT

public:
    enum class Action
    {
        OpenExisting,
        CreateNew
    };

    explicit UnlockDialog(QWidget *parent = nullptr);

    Action action() const;
    std::string path() const;
    SecureString takePassword();

private slots:
    void browseForOpen();
    void browseForCreate();
    void handleOpen();
    void handleCreate();

private:
    Action action_ = Action::OpenExisting;
    QLineEdit *pathEdit_ = nullptr;
    QToolButton *browseButton_ = nullptr;
    SecureLineEdit *passwordEdit_ = nullptr;

    QPushButton *cancelBtn_ = nullptr;
    QPushButton *openBtn_ = nullptr;
    QPushButton *createBtn_ = nullptr;
};