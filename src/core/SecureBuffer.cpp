#include "core/SecureBuffer.h"

#include <cstring>
#include <sodium.h>

SecureBuffer::SecureBuffer() {
    lockMemory();
}

SecureBuffer::SecureBuffer(size_t size) : buffer_(size, 0U) {
    lockMemory();
}

SecureBuffer::SecureBuffer(SecureBuffer &&other) noexcept
    : buffer_(std::move(other.buffer_)), locked_(other.locked_) {
    other.locked_ = false;
}

SecureBuffer &SecureBuffer::operator=(SecureBuffer &&other) noexcept {
    if (this != &other) {
        unlockAndWipe();
        buffer_ = std::move(other.buffer_);
        locked_ = other.locked_;
        other.locked_ = false;
    }
    return *this;
}

SecureBuffer::~SecureBuffer() {
    unlockAndWipe();
}

SecureBuffer SecureBuffer::fromBytes(const unsigned char *data, size_t size) {
    SecureBuffer buf(size);
    if (data && size > 0) {
        std::memcpy(buf.data(), data, size);
    }
    return buf;
}

unsigned char *SecureBuffer::data() {
    return buffer_.empty() ? nullptr : buffer_.data();
}

const unsigned char *SecureBuffer::data() const {
    return buffer_.empty() ? nullptr : buffer_.data();
}

size_t SecureBuffer::size() const {
    return buffer_.size();
}

bool SecureBuffer::empty() const {
    return buffer_.empty();
}

void SecureBuffer::resize(size_t size) {
    buffer_.resize(size, 0U);
}

void SecureBuffer::clear() {
    unlockAndWipe();
    buffer_.clear();
    lockMemory();
}

void SecureBuffer::lockMemory() {
    if (!buffer_.empty() && !locked_) {
        if (sodium_mlock(buffer_.data(), buffer_.size()) == 0) {
            locked_ = true;
        }
    }
}

void SecureBuffer::unlockAndWipe() {
    if (!buffer_.empty()) {
        sodium_memzero(buffer_.data(), buffer_.size());
        if (locked_) {
            sodium_munlock(buffer_.data(), buffer_.size());
            locked_ = false;
        }
    }
}
