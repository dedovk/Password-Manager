#pragma once

#include <cstddef>
#include <vector>

class SecureBuffer {
public:
    SecureBuffer();
    explicit SecureBuffer(size_t size);
    SecureBuffer(const SecureBuffer &) = delete;
    SecureBuffer &operator=(const SecureBuffer &) = delete;
    SecureBuffer(SecureBuffer &&other) noexcept;
    SecureBuffer &operator=(SecureBuffer &&other) noexcept;
    ~SecureBuffer();

    static SecureBuffer fromBytes(const unsigned char *data, size_t size);

    unsigned char *data();
    const unsigned char *data() const;
    size_t size() const;
    bool empty() const;
    void resize(size_t size);
    void clear();

private:
    void lockMemory();
    void unlockAndWipe();

    std::vector<unsigned char> buffer_;
    bool locked_ = false;
};
