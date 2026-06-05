#pragma once

#include <cstddef>
#include <vector>

#include "core/SecureBuffer.h"

class SecureString {
public:
    SecureString();
    SecureString(const SecureString &) = delete;
    SecureString &operator=(const SecureString &) = delete;
    SecureString(SecureString &&other) noexcept;
    SecureString &operator=(SecureString &&other) noexcept;
    ~SecureString();

    void appendByte(unsigned char value);
    void appendBytes(const unsigned char *data, size_t size);
    void popBack();
    void clear();

    const unsigned char *data() const;
    size_t size() const;
    bool empty() const;

    SecureBuffer toBuffer() const;

private:
    SecureBuffer buffer_;
};
