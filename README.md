# 🛡️ Secure Password Manager

A robust, locally hosted Password Manager developed as an Object-Oriented Programming (OOP) coursework project. This application provides a secure, encrypted vault for managing credentials, demonstrating the practical application of OOP design patterns, secure memory management, and modern cryptographic standards.

## 🚀 Key Features

* **Master Password Authentication:** Secures the vault using a master password, verified via a cryptographic "canary" blob and Argon2id key derivation.
* **Strong Authenticated Encryption:** Protects all sensitive data (usernames, passwords, notes) using the XChaCha20-Poly1305 AEAD algorithm with Additional Authenticated Data (AAD).
* **Secure Memory Management:** Prevents memory leaks and swap-space vulnerabilities by utilizing custom `SecureBuffer` and `SecureString` wrappers backed by `sodium_mlock` and `sodium_memzero`.
* **Built-in Password Generator:** Allows users to generate strong, cryptographically secure random passwords with customizable length and character sets.
* **Hierarchical Data Organization:** Supports creating custom groups (folders) to organize entries logically, alongside a real-time search functionality.
* **Clipboard Protection:** Automatically clears copied credentials from the system clipboard after a 10-second countdown to prevent unauthorized access.
* **Inactivity Auto-Lock:** Automatically locks the database and flushes decryption keys from memory after 5 minutes of user inactivity.

---

## 🛠️ Technology Stack

| Component | Technology | Purpose |
| --- | --- | --- |
| **Language** | C++20 | Core application logic and memory management. |
| **Framework** | Qt6 (Widgets, Core, Gui) | Providing a cross-platform Graphical User Interface. |
| **Database** | SQLite3 | Local, serverless storage for the encrypted vault. |
| **Cryptography** | libsodium | Handling encryption, decryption, hashing, and secure memory allocation. |
| **Build System** | CMake | Managing project configuration and dependencies. |

---

## 📐 OOP Architecture & Design Patterns

The project heavily relies on standard software engineering principles to maintain clean, modular, and testable code:

* **Model-View-Controller (MVC):** The application strictly separates the graphical interface (`MainWindow`, UI Widgets) from the application state (`MainController`) and the domain data (`VaultEntry`, `VaultGroup`).
* **Data Access Object (DAO):** Database interactions are abstracted using DAO classes (`EntriesDao`, `GroupsDao`, `MetadataDao`). This isolates SQLite-specific SQL queries from the rest of the business logic.
* **Service Layer:** The `VaultService` acts as the central coordinator, orchestrating database calls and cryptographic operations, ensuring the UI controller never directly handles raw encryption keys.
* **Envelope/Wrapper Pattern:** Sensitive string and byte data are wrapped in `SecureString` and `SecureBuffer` classes, ensuring RAII (Resource Acquisition Is Initialization) principles for automatic memory wiping upon destruction.

---

## 🔒 Security Architecture

The vault employs a two-tier key architecture to allow fast master password changes without requiring a full database re-encryption:

1. **KEK (Key Encryption Key):** Derived from the user's Master Password and a random salt using the `Argon2id13` algorithm.
2. **DEK (Data Encryption Key):** A randomly generated master key that actually encrypts the database entries. The DEK is encrypted by the KEK and stored in the database metadata.

---

## ⚙️ Build Instructions

### Prerequisites

Ensure you have the following installed on your system:

* A C++20 compatible compiler (GCC, Clang, or MSVC)
* CMake (version 3.20 or higher)
* Qt6 framework
* SQLite3 development libraries
* libsodium development libraries
* pkg-config (for locating libsodium)

### Compilation

1. Clone the repository and navigate to the project root directory.
2. Create a build directory and run CMake:

```bash
mkdir build
cd build
cmake ..

```

1. Compile the project:

```bash
cmake --build .

```

1. Run the executable:

```bash
./password_manager.exe

```
