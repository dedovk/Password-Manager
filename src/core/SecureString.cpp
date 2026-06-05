#include "core/SecureString.h"

#include <algorithm>
#include <cstring>

SecureString::SecureString() = default;

SecureString::SecureString(SecureString &&other) noexcept : buffer_(std::move(other.buffer_)) {}

SecureString &SecureString::operator=(SecureString &&other) noexcept {
    if (this != &other) {
        buffer_ = std::move(other.buffer_);
    }
    return *this;
}

SecureString::~SecureString() {
    clear();
}

void SecureString::appendByte(unsigned char value) {
    size_t oldSize = buffer_.size();
    buffer_.resize(oldSize + 1);
    buffer_.data()[oldSize] = value;
}

void SecureString::appendBytes(const unsigned char *data, size_t size) {
    if (!data || size == 0) {
        return;
    }
    size_t oldSize = buffer_.size();
    buffer_.resize(oldSize + size);
    std::memcpy(buffer_.data() + oldSize, data, size);
}

void SecureString::popBack() {
    if (buffer_.empty()) {
        return;
    }
    size_t newSize = buffer_.size() - 1;
    buffer_.resize(newSize);
}

void SecureString::clear() {
    buffer_.clear();
}

const unsigned char *SecureString::data() const {
    return buffer_.data();
}

size_t SecureString::size() const {
    return buffer_.size();
}

bool SecureString::empty() const {
    return buffer_.empty();
}

SecureBuffer SecureString::toBuffer() const {
    return SecureBuffer::fromBytes(data(), size());
}
