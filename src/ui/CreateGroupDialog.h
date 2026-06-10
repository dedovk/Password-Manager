#pragma once

#include <QDialog>
#include <QLineEdit>

class CreateGroupDialog : public QDialog {
    Q_OBJECT

public:
    explicit CreateGroupDialog(QWidget *parent = nullptr);

    QString groupName() const;
    void setGroupName(const QString &name);

private:
    QLineEdit *nameEdit_ = nullptr;
};
