#include "ui/EntryListModel.h"

#include <QString>

EntryListModel::EntryListModel(QObject *parent) : QAbstractListModel(parent) {}

int EntryListModel::rowCount(const QModelIndex &parent) const {
    if (parent.isValid()) {
        return 0;
    }
    return static_cast<int>(entries_.size());
}

QVariant EntryListModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= rowCount()) {
        return QVariant();
    }

    const VaultEntry &entry = entries_[static_cast<size_t>(index.row())];
    if (role == Qt::DisplayRole) {
        return QString::fromStdString(entry.title());
    }
    if (role == SearchRole) {
        std::string hint = entry.title();
        if (!entry.usernameHint().empty()) {
            hint.append(" ");
            hint.append(entry.usernameHint());
        }
        return QString::fromStdString(hint);
    }
    return QVariant();
}

QHash<int, QByteArray> EntryListModel::roleNames() const {
    QHash<int, QByteArray> roles = QAbstractListModel::roleNames();
    roles[SearchRole] = "search";
    return roles;
}

void EntryListModel::setEntries(std::vector<VaultEntry> entries) {
    beginResetModel();
    entries_ = std::move(entries);
    endResetModel();
}

const VaultEntry *EntryListModel::entryAt(int row) const {
    if (row < 0 || row >= rowCount()) {
        return nullptr;
    }
    return &entries_[static_cast<size_t>(row)];
}
