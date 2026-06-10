#include "ui/CreateGroupDialog.h"

#include <QDialogButtonBox>
#include <QFormLayout>

CreateGroupDialog::CreateGroupDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle("Create Group");
    setModal(true);

    auto *layout = new QFormLayout(this);
    nameEdit_ = new QLineEdit(this);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    layout->addRow("Group name:", nameEdit_);
    layout->addRow(buttons);

    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

QString CreateGroupDialog::groupName() const {
    return nameEdit_->text().trimmed();
}

void CreateGroupDialog::setGroupName(const QString &name) {
    nameEdit_->setText(name);
}
