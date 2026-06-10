#include "ui/EntryDetailWidget.h"

#include <QFormLayout>
#include <QGuiApplication>
#include <QClipboard>
#include <QHBoxLayout>
#include <QTimer>

EntryDetailWidget::EntryDetailWidget(QWidget *parent) : QWidget(parent)
{
    auto *layout = new QFormLayout(this);
    layout->setSpacing(15);
    layout->setLabelAlignment(Qt::AlignVCenter);

    titleValue_ = new QLabel(this);
    titleValue_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    QFont titleFont = titleValue_->font();
    titleFont.setPointSize(18);
    titleFont.setBold(true);
    titleValue_->setFont(titleFont);

    QString fieldStyle = "QLineEdit { padding: 4px; border: 1px solid #dcdde1; border-radius: 4px; background-color: #fafafa; color: #333; }";

    usernameValue_ = new QLineEdit(this);
    usernameValue_->setReadOnly(true);
    usernameValue_->setStyleSheet(fieldStyle);

    copyUsernameButton_ = new QToolButton(this);
    copyUsernameButton_->setText("Copy");

    passwordValue_ = new QLineEdit(this);
    passwordValue_->setReadOnly(true);
    passwordValue_->setEchoMode(QLineEdit::Password);
    passwordValue_->setStyleSheet(fieldStyle);

    togglePasswordButton_ = new QToolButton(this);
    togglePasswordButton_->setText(QString::fromUtf8("👁"));
    togglePasswordButton_->setToolTip("Show/Hide Password");

    copyPasswordButton_ = new QToolButton(this);
    copyPasswordButton_->setText("Copy");

    notesValue_ = new QTextEdit(this);
    notesValue_->setReadOnly(true);
    notesValue_->setStyleSheet("QTextEdit { border: 1px solid #dcdde1; border-radius: 4px; background-color: #fafafa; }");
    copyNotesButton_ = new QToolButton(this);
    copyNotesButton_->setText("Copy");

    QString actionButtonStyle = "QToolButton { padding: 4px 12px; border: 1px solid #cccccc; border-radius: 4px; background-color: #ffffff; font-weight: bold; }"
                                "QToolButton:hover { background-color: #e8e8e8; border-color: #aaaaaa; }"
                                "QToolButton:pressed { background-color: #d8d8d8; }";

    copyUsernameButton_->setStyleSheet(actionButtonStyle);
    copyPasswordButton_->setStyleSheet(actionButtonStyle);
    copyNotesButton_->setStyleSheet(actionButtonStyle);
    togglePasswordButton_->setStyleSheet(actionButtonStyle);

    layout->addRow(titleValue_);

    auto *usernameRow = new QHBoxLayout();
    usernameRow->setContentsMargins(0, 0, 0, 0);
    usernameRow->addWidget(usernameValue_, 1);
    usernameRow->addWidget(copyUsernameButton_);
    auto *usernameRowWidget = new QWidget(this);
    usernameRowWidget->setLayout(usernameRow);
    layout->addRow("Username:", usernameRowWidget);

    auto *passwordRow = new QHBoxLayout();
    passwordRow->setContentsMargins(0, 0, 0, 0);
    passwordRow->addWidget(passwordValue_, 1);
    passwordRow->addWidget(togglePasswordButton_);
    passwordRow->addWidget(copyPasswordButton_);
    auto *passwordRowWidget = new QWidget(this);
    passwordRowWidget->setLayout(passwordRow);
    layout->addRow("Password:", passwordRowWidget);

    auto *notesRow = new QHBoxLayout();
    notesRow->setContentsMargins(0, 0, 0, 0);
    notesRow->addWidget(notesValue_, 1);
    notesRow->addWidget(copyNotesButton_);
    auto *notesRowWidget = new QWidget(this);
    notesRowWidget->setLayout(notesRow);
    layout->addRow("Notes:", notesRowWidget);

    setLayout(layout);

    connect(togglePasswordButton_, &QToolButton::clicked, this, [this]()
            {
        passwordVisible_ = !passwordVisible_;
        updatePasswordDisplay(); });

    connect(copyPasswordButton_, &QToolButton::clicked, this, [this]()
            {
        const QString text = QString::fromUtf8(reinterpret_cast<const char *>(password_.data()), static_cast<int>(password_.size()));
        auto *clipboard = QGuiApplication::clipboard();
        if (clipboard && !text.isEmpty()) {
            clipboard->setText(text);
            copyPasswordButton_->setText("Copied!");
            QTimer::singleShot(2000, this, [this]() { copyPasswordButton_->setText("Copy"); });
            emit copiedToClipboard(); 
        } });

    connect(copyUsernameButton_, &QToolButton::clicked, this, [this]()
            {
        const QString text = QString::fromUtf8(reinterpret_cast<const char *>(username_.data()), static_cast<int>(username_.size()));
        auto *clipboard = QGuiApplication::clipboard();
        if (clipboard && !text.isEmpty()) {
            clipboard->setText(text);
            copyUsernameButton_->setText("Copied!");
            QTimer::singleShot(2000, this, [this]() { copyUsernameButton_->setText("Copy"); });
            emit copiedToClipboard();
        } });

    connect(copyNotesButton_, &QToolButton::clicked, this, [this]()
            {
        const QString text = QString::fromUtf8(reinterpret_cast<const char *>(notes_.data()), static_cast<int>(notes_.size()));
        auto *clipboard = QGuiApplication::clipboard();
        if (clipboard && !text.isEmpty()) {
            clipboard->setText(text);
            copyNotesButton_->setText("Copied!");
            QTimer::singleShot(2000, this, [this]() { copyNotesButton_->setText("Copy"); });
            emit copiedToClipboard();
        } });
}

void EntryDetailWidget::updatePasswordDisplay()
{
    if (passwordVisible_)
    {
        passwordValue_->setEchoMode(QLineEdit::Normal);
    }
    else
    {
        passwordValue_->setEchoMode(QLineEdit::Password);
    }
}

void EntryDetailWidget::setDetails(const QString &title, const SecureString &username,
                                   const SecureString &password, const SecureString &notes)
{
    titleValue_->setText(title);

    username_ = SecureString();
    username_.appendBytes(username.data(), username.size());
    usernameValue_->setText(QString::fromUtf8(reinterpret_cast<const char *>(username.data()), static_cast<int>(username.size())));

    password_ = SecureString();
    password_.appendBytes(password.data(), password.size());
    passwordValue_->setText(QString::fromUtf8(reinterpret_cast<const char *>(password.data()), static_cast<int>(password.size())));

    passwordVisible_ = false;
    updatePasswordDisplay();

    notes_ = SecureString();
    notes_.appendBytes(notes.data(), notes.size());
    notesValue_->setPlainText(QString::fromUtf8(reinterpret_cast<const char *>(notes.data()), static_cast<int>(notes.size())));
}

void EntryDetailWidget::clearDetails()
{
    titleValue_->clear();
    usernameValue_->clear();
    passwordValue_->clear();
    notesValue_->clear();
    username_.clear();
    password_.clear();
    notes_.clear();
    passwordVisible_ = false;
}