#include "models/VaultGroup.h"

#include <stdexcept>

VaultGroup::VaultGroup(std::string id, std::optional<std::string> parentId, std::string name)
    : id_(std::move(id)), parentId_(std::move(parentId)) {
    validateName(name);
    name_ = std::move(name);
}

const std::string &VaultGroup::id() const {
    return id_;
}

const std::optional<std::string> &VaultGroup::parentId() const {
    return parentId_;
}

const std::string &VaultGroup::name() const {
    return name_;
}

void VaultGroup::rename(const std::string &name) {
    validateName(name);
    name_ = name;
}

void VaultGroup::validateName(const std::string &name) const {
    if (name.empty()) {
        throw std::invalid_argument("Group name cannot be empty");
    }
}
