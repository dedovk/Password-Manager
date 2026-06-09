#pragma once

#include <QAbstractListModel>

#include <vector>

#include "models/VaultEntry.h"

class EntryListModel : public QAbstractListModel {
    Q_OBJECT

public:
    enum Roles { SearchRole = Qt::UserRole + 1 };

    explicit EntryListModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setEntries(std::vector<VaultEntry> entries);
    const VaultEntry *entryAt(int row) const;

private:
    std::vector<VaultEntry> entries_;
};
