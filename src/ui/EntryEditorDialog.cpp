#include "ui/EntryEditorDialog.h"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <vector>
#include <string>
#include <sodium.h>

EntryEditorDialog::EntryEditorDialog(QWidget *parent) : QDialog(parent)
{
    setWindowTitle("Entry Editor");
    setModal(true);
    resize(400, 450);

    auto *layout = new QFormLayout(this);

    titleEdit_ = new QLineEdit(this);
    usernameEdit_ = new QLineEdit(this);
    passwordEdit_ = new SecureLineEdit(this);
    notesEdit_ = new QPlainTextEdit(this);

    layout->addRow("Title:", titleEdit_);
    layout->addRow("Username:", usernameEdit_);
    layout->addRow("Password:", passwordEdit_);

    generatorGroup_ = new QGroupBox("Password Generator", this);
    auto *genLayout = new QVBoxLayout(generatorGroup_);

    auto *lenLayout = new QHBoxLayout();
    lenLayout->addWidget(new QLabel("Length:", this));

    lengthSlider_ = new QSlider(Qt::Horizontal, this);
    lengthSlider_->setRange(6, 30);
    lengthSlider_->setValue(16);

    lengthSpin_ = new QSpinBox(this);
    lengthSpin_->setRange(6, 30);
    lengthSpin_->setValue(16);

    connect(lengthSlider_, &QSlider::valueChanged, lengthSpin_, &QSpinBox::setValue);
    connect(lengthSpin_, &QSpinBox::valueChanged, lengthSlider_, &QSlider::setValue);

    lenLayout->addWidget(lengthSlider_);
    lenLayout->addWidget(lengthSpin_);

    auto *chkLayout = new QHBoxLayout();
    chkUpper_ = new QCheckBox("A-Z", this);
    chkLower_ = new QCheckBox("a-z", this);
    chkNumbers_ = new QCheckBox("0-9", this);
    chkSymbols_ = new QCheckBox("!@#", this);

    chkUpper_->setChecked(true);
    chkLower_->setChecked(true);
    chkNumbers_->setChecked(true);
    chkSymbols_->setChecked(true);

    chkLayout->addWidget(chkUpper_);
    chkLayout->addWidget(chkLower_);
    chkLayout->addWidget(chkNumbers_);
    chkLayout->addWidget(chkSymbols_);

    generateBtn_ = new QPushButton("Generate", this);
    generateBtn_->setStyleSheet("QPushButton { font-weight: bold; padding: 6px; border: 1px solid #cccccc; border-radius: 4px; background-color: #f8f8f8; }"
                                "QPushButton:hover { background-color: #e8e8e8; }");

    genLayout->addLayout(lenLayout);
    genLayout->addLayout(chkLayout);
    genLayout->addWidget(generateBtn_);

    layout->addRow("", generatorGroup_);

    layout->addRow("Notes:", notesEdit_);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    layout->addRow(buttons);

    connect(generateBtn_, &QPushButton::clicked, this, &EntryEditorDialog::generatePassword);
    connect(chkUpper_, &QCheckBox::stateChanged, this, &EntryEditorDialog::validateCheckboxes);
    connect(chkLower_, &QCheckBox::stateChanged, this, &EntryEditorDialog::validateCheckboxes);
    connect(chkNumbers_, &QCheckBox::stateChanged, this, &EntryEditorDialog::validateCheckboxes);
    connect(chkSymbols_, &QCheckBox::stateChanged, this, &EntryEditorDialog::validateCheckboxes);

    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

void EntryEditorDialog::validateCheckboxes()
{
    int checkedCount = 0;
    if (chkUpper_->isChecked())
        checkedCount++;
    if (chkLower_->isChecked())
        checkedCount++;
    if (chkNumbers_->isChecked())
        checkedCount++;
    if (chkSymbols_->isChecked())
        checkedCount++;

    chkUpper_->setEnabled(checkedCount > 1 || !chkUpper_->isChecked());
    chkLower_->setEnabled(checkedCount > 1 || !chkLower_->isChecked());
    chkNumbers_->setEnabled(checkedCount > 1 || !chkNumbers_->isChecked());
    chkSymbols_->setEnabled(checkedCount > 1 || !chkSymbols_->isChecked());
}

void EntryEditorDialog::generatePassword()
{
    std::vector<std::string> selectedPools;
    std::string combinedPool = "";

    if (chkUpper_->isChecked())
    {
        std::string s = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
        selectedPools.push_back(s);
        combinedPool += s;
    }
    if (chkLower_->isChecked())
    {
        std::string s = "abcdefghijklmnopqrstuvwxyz";
        selectedPools.push_back(s);
        combinedPool += s;
    }
    if (chkNumbers_->isChecked())
    {
        std::string s = "0123456789";
        selectedPools.push_back(s);
        combinedPool += s;
    }
    if (chkSymbols_->isChecked())
    {
        std::string s = "!@#$%^&*()_+-=[]{}|;:,.<>?";
        selectedPools.push_back(s);
        combinedPool += s;
    }

    if (combinedPool.empty())
        return;

    int len = lengthSpin_->value();
    std::string rawPass;

    for (const auto &pool : selectedPools)
    {
        if (rawPass.length() < static_cast<size_t>(len))
        {
            uint32_t idx = randombytes_uniform(pool.size());
            rawPass += pool[idx];
        }
    }

    while (rawPass.length() < static_cast<size_t>(len))
    {
        uint32_t idx = randombytes_uniform(combinedPool.size());
        rawPass += combinedPool[idx];
    }

    for (size_t i = rawPass.length() - 1; i > 0; --i)
    {
        uint32_t j = randombytes_uniform(i + 1);
        std::swap(rawPass[i], rawPass[j]);
    }

    SecureString newPass;
    newPass.appendBytes(reinterpret_cast<const unsigned char *>(rawPass.data()), rawPass.length());

    sodium_memzero(rawPass.data(), rawPass.length());

    passwordEdit_->setSecureText(newPass);
}

QString EntryEditorDialog::titleText() const
{
    return titleEdit_->text().trimmed();
}

SecureString EntryEditorDialog::takeUsername()
{
    SecureString out;
    QByteArray bytes = usernameEdit_->text().toUtf8();
    if (!bytes.isEmpty())
    {
        out.appendBytes(reinterpret_cast<const unsigned char *>(bytes.data()),
                        static_cast<size_t>(bytes.size()));
    }
    usernameEdit_->clear();
    return out;
}

SecureString EntryEditorDialog::takePassword()
{
    return passwordEdit_->takeSecureText();
}

SecureString EntryEditorDialog::takeNotes()
{
    SecureString out;
    QByteArray bytes = notesEdit_->toPlainText().toUtf8();
    if (!bytes.isEmpty())
    {
        out.appendBytes(reinterpret_cast<const unsigned char *>(bytes.data()),
                        static_cast<size_t>(bytes.size()));
    }
    notesEdit_->clear();
    return out;
}

void EntryEditorDialog::setInitialValues(const QString &title,
                                         const SecureString &username,
                                         const SecureString &password,
                                         const SecureString &notes)
{
    titleEdit_->setText(title);

    QString userText = QString::fromUtf8(reinterpret_cast<const char *>(username.data()), static_cast<int>(username.size()));
    usernameEdit_->setText(userText);

    passwordEdit_->setSecureText(password);

    QString notesText = QString::fromUtf8(reinterpret_cast<const char *>(notes.data()), static_cast<int>(notes.size()));
    notesEdit_->setPlainText(notesText);
}