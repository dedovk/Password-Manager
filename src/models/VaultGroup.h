#pragma once

#include <optional>
#include <string>

class VaultGroup {
public:
    VaultGroup(std::string id, std::optional<std::string> parentId, std::string name);

    const std::string &id() const;
    const std::optional<std::string> &parentId() const;
    const std::string &name() const;

    void rename(const std::string &name);

private:
    void validateName(const std::string &name) const;

    std::string id_;
    std::optional<std::string> parentId_;
    std::string name_;
};
