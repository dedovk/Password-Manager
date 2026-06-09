#include "ui/GroupTreeModel.h"

#include <algorithm>
#include <optional>
#include <QString>

GroupTreeModel::GroupTreeModel(QObject *parent) : QAbstractItemModel(parent) {
    root_ = std::make_unique<Node>(Node{VaultGroup("root", std::nullopt, "root"), nullptr, {}});
}

QModelIndex GroupTreeModel::index(int row, int column, const QModelIndex &parent) const {
    if (column != 0 || row < 0) {
        return QModelIndex();
    }

    Node *parentNode = nodeFromIndex(parent);

    if (!parentNode) {
        if (row >= static_cast<int>(roots_.size())) {
            return QModelIndex();
        }
        return createIndex(row, column, roots_[static_cast<size_t>(row)]);
    }

    if (row >= static_cast<int>(parentNode->children.size())) {
        return QModelIndex();
    }
    return createIndex(row, column, parentNode->children[static_cast<size_t>(row)].get());
}

QModelIndex GroupTreeModel::parent(const QModelIndex &child) const {
    Node *node = nodeFromIndex(child);
    if (!node || !node->parent || node->parent == root_.get()) {
        return QModelIndex();
    }

    Node *parentNode = node->parent;
    Node *grandParent = parentNode->parent;
    if (!grandParent || grandParent == root_.get()) {
        auto it = std::find(roots_.begin(), roots_.end(), parentNode);
        if (it == roots_.end()) {
            return QModelIndex();
        }
        return createIndex(static_cast<int>(std::distance(roots_.begin(), it)), 0, parentNode);
    }

    auto &siblings = grandParent->children;
    for (size_t i = 0; i < siblings.size(); ++i) {
        if (siblings[i].get() == parentNode) {
            return createIndex(static_cast<int>(i), 0, parentNode);
        }
    }
    return QModelIndex();
}

int GroupTreeModel::rowCount(const QModelIndex &parent) const {
    Node *parentNode = nodeFromIndex(parent);
    if (!parentNode) {
        return static_cast<int>(roots_.size());
    }
    return static_cast<int>(parentNode->children.size());
}

int GroupTreeModel::columnCount(const QModelIndex &parent) const {
    (void)parent;
    return 1;
}

QVariant GroupTreeModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid()) {
        return QVariant();
    }

    Node *node = nodeFromIndex(index);
    if (!node) {
        return QVariant();
    }

    if (role == Qt::DisplayRole) {
        return QString::fromStdString(node->group.name());
    }

    return QVariant();
}

void GroupTreeModel::setGroups(std::vector<VaultGroup> groups) {
    beginResetModel();
    roots_.clear();
    indexById_.clear();
    root_->children.clear();

    std::vector<std::unique_ptr<Node>> nodes;
    nodes.reserve(groups.size());

    for (auto &group : groups) {
        nodes.emplace_back(std::make_unique<Node>(Node{std::move(group), root_.get(), {}}));
    }

    for (auto &node : nodes) {
        indexById_[node->group.id()] = node.get();
    }

    for (auto &node : nodes) {
        const auto &parentId = node->group.parentId();
        if (parentId.has_value()) {
            auto it = indexById_.find(*parentId);
            if (it != indexById_.end()) {
                node->parent = it->second;
                it->second->children.push_back(std::move(node));
                continue;
            }
        }
        roots_.push_back(node.get());
        root_->children.push_back(std::move(node));
    }

    endResetModel();
}

const VaultGroup *GroupTreeModel::groupFromIndex(const QModelIndex &index) const {
    Node *node = nodeFromIndex(index);
    return node ? &node->group : nullptr;
}

GroupTreeModel::Node *GroupTreeModel::nodeFromIndex(const QModelIndex &index) const {
    if (!index.isValid()) {
        return nullptr;
    }
    return static_cast<Node *>(index.internalPointer());
}
