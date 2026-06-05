cmake_minimum_required(VERSION 3.20)

project(PasswordManager LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Core Gui)
find_package(SQLite3 REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(SODIUM REQUIRED libsodium)

add_executable(password_manager
    src/main.cpp
    src/core/SecureBuffer.cpp
    src/core/SecureString.cpp
    src/crypto/CryptoService.cpp
    src/db/Database.cpp
    src/db/Migrations.cpp
    src/dao/MetadataDao.cpp
    src/dao/GroupsDao.cpp
    src/dao/EntriesDao.cpp
    src/dao/FieldsDao.cpp
    src/models/VaultEntry.cpp
    src/models/VaultField.cpp
    src/models/VaultGroup.cpp
    src/service/VaultService.cpp
    src/ui/MainWindow.cpp
    src/ui/EntryListModel.cpp
    src/ui/EntryDetailWidget.cpp
    src/ui/GroupTreeModel.cpp
    src/ui/UnlockDialog.cpp
    src/ui/SecureLineEdit.cpp
    src/ui/CreateGroupDialog.cpp
    src/ui/EntryEditorDialog.cpp
    src/controller/MainController.cpp
)

target_include_directories(password_manager PRIVATE
    ${SODIUM_INCLUDE_DIRS}
    src
)

target_link_libraries(password_manager PRIVATE
    Qt6::Widgets
    Qt6::Core
    Qt6::Gui
    SQLite::SQLite3
    ${SODIUM_LIBRARIES}
)

if(SODIUM_CFLAGS_OTHER)
    target_compile_options(password_manager PRIVATE ${SODIUM_CFLAGS_OTHER})
endif()
