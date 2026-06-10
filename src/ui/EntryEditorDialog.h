#pragma once

#include <QDialog>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QCheckBox>
#include <QSpinBox>
#include <QSlider>
#include <QPushButton>
#include <QGroupBox>

#include "core/SecureString.h"
#include "ui/SecureLineEdit.h"

class EntryEditorDialog : public QDialog
{
    Q_OBJECT

public:
    explicit EntryEditorDialog(QWidget *parent = nullptr);

    QString titleText() const;
    SecureString takeUsername();
    SecureString takePassword();
    SecureString takeNotes();

    void setInitialValues(const QString &title,
                          const SecureString &username,
                          const SecureString &password,
                          const SecureString &notes);

private slots:
    void generatePassword();
    void validateCheckboxes();

private:
    QLineEdit *titleEdit_ = nullptr;
    QLineEdit *usernameEdit_ = nullptr;
    SecureLineEdit *passwordEdit_ = nullptr;
    QPlainTextEdit *notesEdit_ = nullptr;

    QGroupBox *generatorGroup_ = nullptr;
    QSpinBox *lengthSpin_ = nullptr;
    QSlider *lengthSlider_ = nullptr;
    QCheckBox *chkUpper_ = nullptr;
    QCheckBox *chkLower_ = nullptr;
    QCheckBox *chkNumbers_ = nullptr;
    QCheckBox *chkSymbols_ = nullptr;
    QPushButton *generateBtn_ = nullptr;
};