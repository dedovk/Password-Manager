#include "ui/UnlockDialog.h"

#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QPushButton>
#include <QMessageBox>
#include <QFileInfo>
#include <QScreen>
#include <QGuiApplication>

UnlockDialog::UnlockDialog(QWidget *parent) : QDialog(parent)
{
    setWindowTitle("Unlock or Create Vault");
    setModal(true);
    resize(480, 200);

    if (QScreen *screen = QGuiApplication::primaryScreen())
    {
        QRect screenGeometry = screen->availableGeometry();
        int x = screenGeometry.center().x() - width() / 2;
        int y = screenGeometry.center().y() - height() / 2;
        move(x, y);
    }

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(25, 25, 25, 20);
    mainLayout->setSpacing(20);

    auto *formLayout = new QFormLayout();
    formLayout->setSpacing(12);
    formLayout->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);

    auto *pathRow = new QHBoxLayout();
    pathRow->setContentsMargins(0, 0, 0, 0);

    pathEdit_ = new QLineEdit(this);
    pathEdit_->setPlaceholderText("Select database file...");
    pathEdit_->setMinimumHeight(32);
    pathEdit_->setStyleSheet("QLineEdit { padding: 4px 8px; border: 1px solid #c0c0c0; border-radius: 4px; background-color: #ffffff; font-size: 13px; }");

    browseButton_ = new QToolButton(this);
    browseButton_->setText("Browse...");
    browseButton_->setMinimumHeight(32);
    browseButton_->setStyleSheet("QToolButton { padding: 4px 12px; border: 1px solid #c0c0c0; border-radius: 4px; background-color: #f0f0f0; }"
                                 "QToolButton:hover { background-color: #e0e0e0; }");

    pathRow->addWidget(pathEdit_, 1);
    pathRow->addWidget(browseButton_);

    auto *pathWidget = new QWidget(this);
    pathWidget->setLayout(pathRow);

    passwordEdit_ = new SecureLineEdit(this);
    passwordEdit_->setPlaceholderText("Enter master password");
    passwordEdit_->setMinimumHeight(32);
    passwordEdit_->setStyleSheet("QLineEdit { padding: 4px 8px; border: 1px solid #c0c0c0; border-radius: 4px; background-color: #ffffff; font-size: 13px; }");

    formLayout->addRow("Vault File:", pathWidget);
    formLayout->addRow("Password:", passwordEdit_);

    auto *buttonLayout = new QHBoxLayout();
    buttonLayout->setContentsMargins(0, 10, 0, 0);

    cancelBtn_ = new QPushButton("Cancel", this);
    createBtn_ = new QPushButton("Create New", this);
    openBtn_ = new QPushButton("Open Vault", this);

    cancelBtn_->setMinimumHeight(34);
    createBtn_->setMinimumHeight(34);
    openBtn_->setMinimumHeight(34);
    cancelBtn_->setCursor(Qt::PointingHandCursor);
    createBtn_->setCursor(Qt::PointingHandCursor);
    openBtn_->setCursor(Qt::PointingHandCursor);

    cancelBtn_->setStyleSheet("QPushButton { border: none; color: #666666; background: transparent; padding: 6px 16px; font-weight: 500; font-size: 13px; }"
                              "QPushButton:hover { color: #000000; background-color: #f0f0f0; border-radius: 4px; }");

    createBtn_->setStyleSheet("QPushButton { padding: 6px 16px; border: 1px solid #aaaaaa; border-radius: 4px; background-color: #ffffff; font-weight: bold; color: #333333; font-size: 13px; }"
                              "QPushButton:hover { background-color: #f5f5f5; }");

    openBtn_->setStyleSheet("QPushButton { padding: 6px 20px; border: none; border-radius: 4px; background-color: #2a82da; color: white; font-weight: bold; font-size: 13px; }"
                            "QPushButton:hover { background-color: #3292f2; }"
                            "QPushButton:pressed { background-color: #1e6bba; }");

    buttonLayout->addWidget(cancelBtn_);
    buttonLayout->addStretch(1);
    buttonLayout->addWidget(createBtn_);
    buttonLayout->addWidget(openBtn_);

    mainLayout->addLayout(formLayout);
    mainLayout->addLayout(buttonLayout);

    connect(browseButton_, &QToolButton::clicked, this, [this]()
            { browseForOpen(); });

    connect(openBtn_, &QPushButton::clicked, this, [this]()
            { handleOpen(); });
    connect(createBtn_, &QPushButton::clicked, this, [this]()
            { handleCreate(); });
    connect(cancelBtn_, &QPushButton::clicked, this, &UnlockDialog::reject);
}

UnlockDialog::Action UnlockDialog::action() const
{
    return action_;
}

std::string UnlockDialog::path() const
{
    return pathEdit_->text().toStdString();
}

SecureString UnlockDialog::takePassword()
{
    return passwordEdit_->takeSecureText();
}

void UnlockDialog::handleOpen()
{
    if (pathEdit_->text().trimmed().isEmpty())
    {
        browseForOpen();
    }

    if (pathEdit_->text().trimmed().isEmpty())
    {
        return;
    }

    if (passwordEdit_->text().isEmpty())
    {
        QMessageBox::warning(this, "Error", "Password cannot be empty.");
        passwordEdit_->setFocus();
        return;
    }

    action_ = Action::OpenExisting;
    accept();
}

void UnlockDialog::handleCreate()
{
    if (pathEdit_->text().trimmed().isEmpty())
    {
        browseForCreate();
    }

    QString currentPath = pathEdit_->text().trimmed();
    if (currentPath.isEmpty())
    {
        return;
    }

    if (QFileInfo(currentPath).exists())
    {
        QMessageBox::critical(this, "Error",
                              "This file already exists!\n\n"
                              "If you want to open it, please click 'Open Vault'.\n"
                              "To create a new vault, specify a new file name.");
        return;
    }

    if (passwordEdit_->text().isEmpty())
    {
        QMessageBox::warning(this, "Error", "You must set a master password for a new vault.");
        passwordEdit_->setFocus();
        return;
    }

    action_ = Action::CreateNew;
    accept();
}

void UnlockDialog::browseForOpen()
{
    QString path = QFileDialog::getOpenFileName(this, "Open Vault", QString(),
                                                "SQLite DB (*.db);;All files (*.*)");
    if (!path.isEmpty())
    {
        pathEdit_->setText(path);
    }
}

void UnlockDialog::browseForCreate()
{
    QString path = QFileDialog::getSaveFileName(this, "Create Vault", QString(),
                                                "SQLite DB (*.db);;All files (*.*)");
    if (!path.isEmpty())
    {
        QFileInfo fileInfo(path);
        if (fileInfo.suffix().isEmpty())
        {
            path += ".db";
        }
        pathEdit_->setText(path);
    }
}