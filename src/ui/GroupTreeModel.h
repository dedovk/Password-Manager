#pragma once

#include <QAbstractItemModel>

#include <memory>
#include <unordered_map>
#include <vector>

#include "models/VaultGroup.h"

class GroupTreeModel : public QAbstractItemModel {
    Q_OBJECT

public:
    explicit GroupTreeModel(QObject *parent = nullptr);

    QModelIndex index(int row, int column, const QModelIndex &parent) const override;
    QModelIndex parent(const QModelIndex &child) const override;
    int rowCount(const QModelIndex &parent) const override;
    int columnCount(const QModelIndex &parent) const override;
    QVariant data(const QModelIndex &index, int role) const override;

    void setGroups(std::vector<VaultGroup> groups);
    const VaultGroup *groupFromIndex(const QModelIndex &index) const;

private:
    struct Node {
        VaultGroup group;
        Node *parent = nullptr;
        std::vector<std::unique_ptr<Node>> children;
    };

    Node *nodeFromIndex(const QModelIndex &index) const;

    std::unique_ptr<Node> root_;
    std::vector<Node *> roots_;
    std::unordered_map<std::string, Node *> indexById_;
};
