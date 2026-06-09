#include "ui/SecureLineEdit.h"

#include <QKeyEvent>
#include <QIcon>
#include <QPainter>
#include <QPixmap>

SecureLineEdit::SecureLineEdit(QWidget *parent) : QLineEdit(parent)
{
    setEchoMode(QLineEdit::Password);

    QPixmap pixmap(22, 22);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    QFont f = painter.font();
    f.setPointSize(12);
    painter.setFont(f);
    painter.setPen(palette().color(QPalette::WindowText));
    painter.drawText(pixmap.rect(), Qt::AlignCenter, QString::fromUtf8("👁"));
    QIcon eyeIcon(pixmap);

    toggleViewAction_ = addAction(eyeIcon, QLineEdit::TrailingPosition);

    connect(toggleViewAction_, &QAction::triggered, this, [this]()
            {
        if (echoMode() == QLineEdit::Password) {
            setEchoMode(QLineEdit::Normal);
        } else {
            setEchoMode(QLineEdit::Password);
        }
        updateDisplayText(); });
}

SecureString SecureLineEdit::takeSecureText()
{
    SecureString out = std::move(secureText_);
    secureText_ = SecureString();
    clear();
    return out;
}

void SecureLineEdit::clearSecure()
{
    secureText_.clear();
    clear();
}

void SecureLineEdit::setSecureText(const SecureString &text)
{
    secureText_.clear();
    if (!text.empty())
    {
        secureText_.appendBytes(text.data(), text.size());
    }
    updateDisplayText();
    setCursorPosition(this->text().size());
}

void SecureLineEdit::updateDisplayText()
{
    if (echoMode() == QLineEdit::Password)
    {
        setText(QString(static_cast<int>(secureText_.size()), QChar('*')));
    }
    else
    {
        setText(QString::fromUtf8(reinterpret_cast<const char *>(secureText_.data()), static_cast<int>(secureText_.size())));
    }
}

void SecureLineEdit::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter)
    {
        QLineEdit::keyPressEvent(event);
        return;
    }

    if (event->key() == Qt::Key_Backspace)
    {
        secureText_.popBack();
    }
    else if (event->key() == Qt::Key_Delete)
    {
        secureText_.clear();
    }
    else
    {
        const QString text = event->text();
        if (!text.isEmpty())
        {
            const QByteArray bytes = text.toUtf8();
            secureText_.appendBytes(reinterpret_cast<const unsigned char *>(bytes.data()),
                                    static_cast<size_t>(bytes.size()));
        }
    }

    updateDisplayText();
    setCursorPosition(text().size());
    event->accept();
}