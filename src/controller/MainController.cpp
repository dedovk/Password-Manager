#include "controller/MainController.h"

#include <QAction>
#include <QApplication>
#include <QItemSelectionModel>
#include <QLineEdit>
#include <QMessageBox>
#include <QRegularExpression>
#include <QToolButton>
#include <QMenu>
#include <QClipboard>
#include <QMouseEvent>
#include <cstdlib>

#include "ui/CreateGroupDialog.h"
#include "ui/EntryEditorDialog.h"
#include "ui/UnlockDialog.h"

MainController::MainController(MainWindow *window) : QObject(window), window_(window)
{
    entryModel_ = new EntryListModel(window_);
    entryProxy_ = new QSortFilterProxyModel(window_);
    entryProxy_->setSourceModel(entryModel_);
    entryProxy_->setFilterRole(EntryListModel::SearchRole);
    entryProxy_->setFilterCaseSensitivity(Qt::CaseInsensitive);
    entryProxy_->setFilterRegularExpression(QRegularExpression(".*"));

    groupModel_ = new GroupTreeModel(window_);
    window_->groupTreeView()->setModel(groupModel_);

    window_->entryListView()->setModel(entryProxy_);

    QObject::connect(window_->searchEdit(), &QLineEdit::textChanged, window_,
                     [this](const QString &text)
                     {
                         const QString escaped = QRegularExpression::escape(text);
                         const QString pattern = QString(".*%1.*").arg(escaped);
                         entryProxy_->setFilterRegularExpression(
                             QRegularExpression(pattern, QRegularExpression::CaseInsensitiveOption));
                     });

    QObject::connect(window_->searchClearButton(), &QToolButton::clicked, window_,
                     [this]()
                     { window_->searchEdit()->clear(); });

    QObject::connect(window_->entryListView()->selectionModel(),
                     &QItemSelectionModel::selectionChanged, window_,
                     [this](const QItemSelection &selected, const QItemSelection &)
                     {
                         if (selected.indexes().isEmpty())
                         {
                             window_->entryDetail()->clearDetails();
                             return;
                         }

                         QModelIndex proxyIndex = selected.indexes().first();
                         QModelIndex sourceIndex = entryProxy_->mapToSource(proxyIndex);
                         const VaultEntry *entry = entryModel_->entryAt(sourceIndex.row());
                         if (!entry)
                         {
                             window_->entryDetail()->clearDetails();
                             return;
                         }

                         SecureString username;
                         SecureString password;
                         SecureString notes;
                         if (!vaultService_.decryptEntry(*entry, username, password, notes))
                         {
                             window_->entryDetail()->clearDetails();
                             return;
                         }

                         window_->entryDetail()->setDetails(
                             QString::fromStdString(entry->title()), username, password, notes);
                     });

    QObject::connect(window_->groupTreeView()->selectionModel(),
                     &QItemSelectionModel::selectionChanged, window_,
                     [this](const QItemSelection &selected, const QItemSelection &)
                     {
                         if (selected.indexes().isEmpty())
                         {
                             entryModel_->setEntries({});
                             window_->entryDetail()->clearDetails();
                             return;
                         }
                         const VaultGroup *group =
                             groupModel_->groupFromIndex(selected.indexes().first());
                         if (!group)
                         {
                             entryModel_->setEntries({});
                             window_->entryDetail()->clearDetails();
                             return;
                         }
                         auto entries = vaultService_.listEntriesByGroup(group->id());
                         entryModel_->setEntries(std::move(entries));
                     });

    QObject::connect(window_->createGroupAction(), &QAction::triggered, window_, [this]()
                     {
        CreateGroupDialog dialog(window_);
        if (dialog.exec() != QDialog::Accepted) {
            return;
        }
        const QString name = dialog.groupName();
        if (name.isEmpty()) {
            return;
        }

        std::optional<std::string> parentId;
        QModelIndex current = window_->groupTreeView()->currentIndex();
        if (current.isValid()) {
            const VaultGroup *parentGroup = groupModel_->groupFromIndex(current);
            if (parentGroup) {
                parentId = parentGroup->id();
            }
        }

        vaultService_.createGroup(name.toStdString(), parentId);
        refreshGroups(); });

    QObject::connect(window_->editGroupAction(), &QAction::triggered, window_, [this]()
                     {
        QModelIndex current = window_->groupTreeView()->currentIndex();
        if (!current.isValid()) {
            QMessageBox::information(window_, "Group", "Please select a group to edit.");
            return;
        }
        const VaultGroup *group = groupModel_->groupFromIndex(current);
        if (!group) {
            return;
        }

        CreateGroupDialog dialog(window_);
        dialog.setWindowTitle("Edit Group");
        dialog.setGroupName(QString::fromStdString(group->name()));

        if (dialog.exec() != QDialog::Accepted) {
            return;
        }
        const QString name = dialog.groupName();
        if (name.isEmpty()) {
            return;
        }

        VaultGroup updatedGroup(group->id(), group->parentId(), name.toStdString());
        if (vaultService_.updateGroup(updatedGroup)) {
            refreshGroups();
        } else {
            QMessageBox::warning(window_, "Error", "Failed to update group.");
        } });

    QObject::connect(window_->deleteGroupAction(), &QAction::triggered, window_, [this]()
                     {
        QModelIndex current = window_->groupTreeView()->currentIndex();
        if (!current.isValid()) {
            QMessageBox::information(window_, "Group", "Please select a group to delete.");
            return;
        }
        const VaultGroup *group = groupModel_->groupFromIndex(current);
        if (!group) {
            return;
        }

        auto reply = QMessageBox::question(window_, "Delete Group",
            QString("Are you sure you want to delete the group '%1'?\nAll entries inside will also be deleted!")
            .arg(QString::fromStdString(group->name())),
            QMessageBox::Yes | QMessageBox::No);

        if (reply == QMessageBox::Yes) {
            if (vaultService_.deleteGroup(group->id())) {
                refreshGroups();
                entryModel_->setEntries({});
                window_->entryDetail()->clearDetails();
            } else {
                QMessageBox::warning(window_, "Error", "Failed to delete group.");
            }
        } });

    QObject::connect(window_->createEntryAction(), &QAction::triggered, window_, [this]()
                     {
        QModelIndex current = window_->groupTreeView()->currentIndex();
        if (!current.isValid()) {
            QMessageBox::information(window_, "Entry", "Select a group first.");
            return;
        }
        const VaultGroup *group = groupModel_->groupFromIndex(current);
        if (!group) {
            return;
        }

        EntryEditorDialog dialog(window_);
        if (dialog.exec() != QDialog::Accepted) {
            return;
        }
        if (dialog.titleText().isEmpty()) {
            QMessageBox::information(window_, "Entry", "Title is required.");
            return;
        }

        SecureString username = dialog.takeUsername();
        SecureString password = dialog.takePassword();
        SecureString notes = dialog.takeNotes();
        vaultService_.createEntry(group->id(), dialog.titleText().toStdString(),
                                  "", username, password, notes);
        refreshEntriesForSelectedGroup(); });

    QObject::connect(window_->editEntryAction(), &QAction::triggered, window_, [this]()
                     {
        QItemSelectionModel *selectionModel = window_->entryListView()->selectionModel();
        if (!selectionModel->hasSelection()) {
            QMessageBox::information(window_, "Entry", "Please select an entry to edit.");
            return;
        }

        QModelIndex proxyIndex = selectionModel->selectedIndexes().first();
        QModelIndex sourceIndex = entryProxy_->mapToSource(proxyIndex);
        const VaultEntry *entry = entryModel_->entryAt(sourceIndex.row());
        if (!entry) {
            return;
        }

        SecureString username;
        SecureString password;
        SecureString notes;
        if (!vaultService_.decryptEntry(*entry, username, password, notes)) {
            QMessageBox::warning(window_, "Error", "Failed to decrypt entry for editing.");
            return;
        }

        EntryEditorDialog dialog(window_);
        dialog.setWindowTitle("Edit Entry");
        dialog.setInitialValues(QString::fromStdString(entry->title()),
                                username, password, notes);

        if (dialog.exec() != QDialog::Accepted) {
            return;
        }
        if (dialog.titleText().isEmpty()) {
            QMessageBox::information(window_, "Entry", "Title is required.");
            return;
        }

        SecureString newUsername = dialog.takeUsername();
        SecureString newPassword = dialog.takePassword();
        SecureString newNotes = dialog.takeNotes();

        if (vaultService_.updateEntry(entry->id(), entry->groupId(),
                                      dialog.titleText().toStdString(),
                                      "", 
                                      newUsername, newPassword, newNotes)) {
            refreshEntriesForSelectedGroup();
            window_->entryDetail()->clearDetails();
        } else {
            QMessageBox::warning(window_, "Error", "Failed to update entry.");
        } });

    QObject::connect(window_->deleteEntryAction(), &QAction::triggered, window_, [this]()
                     {
        QItemSelectionModel *selectionModel = window_->entryListView()->selectionModel();
        if (!selectionModel->hasSelection()) {
            QMessageBox::information(window_, "Entry", "Please select an entry to delete.");
            return;
        }

        QModelIndex proxyIndex = selectionModel->selectedIndexes().first();
        QModelIndex sourceIndex = entryProxy_->mapToSource(proxyIndex);
        const VaultEntry *entry = entryModel_->entryAt(sourceIndex.row());
        if (!entry) {
            return;
        }

        auto reply = QMessageBox::question(window_, "Delete Entry",
            QString("Are you sure you want to delete the entry '%1'?")
            .arg(QString::fromStdString(entry->title())),
            QMessageBox::Yes | QMessageBox::No);

        if (reply == QMessageBox::Yes) {
            if (vaultService_.deleteEntry(entry->id())) {
                refreshEntriesForSelectedGroup();
                window_->entryDetail()->clearDetails();
            } else {
                QMessageBox::warning(window_, "Error", "Failed to delete entry.");
            }
        } });

    QObject::connect(window_->entryListView(), &QAbstractItemView::doubleClicked, window_, [this](const QModelIndex &)
                     { window_->editEntryAction()->trigger(); });

    QObject::connect(window_->groupTreeView(), &QWidget::customContextMenuRequested, window_, [this](const QPoint &pos)
                     {
        QModelIndex index = window_->groupTreeView()->indexAt(pos);
        QMenu menu(window_);
        if (!index.isValid()) {

            window_->groupTreeView()->clearSelection();
            window_->groupTreeView()->setCurrentIndex(QModelIndex());
            menu.addAction(window_->createGroupAction());
        } else {

            window_->groupTreeView()->setCurrentIndex(index);
            menu.addAction(window_->createGroupAction());
            menu.addAction(window_->editGroupAction());
            menu.addSeparator();
            menu.addAction(window_->deleteGroupAction());
        }
        menu.exec(window_->groupTreeView()->mapToGlobal(pos)); });

    QObject::connect(window_->entryListView(), &QWidget::customContextMenuRequested, window_, [this](const QPoint &pos)
                     {
        QModelIndex index = window_->entryListView()->indexAt(pos);
        QMenu menu(window_);
        if (!index.isValid()) {

            window_->entryListView()->clearSelection();
            window_->entryListView()->setCurrentIndex(QModelIndex());
            menu.addAction(window_->createEntryAction());
        } else {

            window_->entryListView()->setCurrentIndex(index);
            menu.addAction(window_->createEntryAction());
            menu.addAction(window_->editEntryAction());
            menu.addSeparator();
            menu.addAction(window_->deleteEntryAction());
        }
        menu.exec(window_->entryListView()->mapToGlobal(pos)); });

    QObject::connect(window_->lockAction(), &QAction::triggered, window_, [this]()
                     { lockVault(false); });

    clipboardCountdownTimer_ = new QTimer(this);
    clipboardCountdownTimer_->setInterval(1000);
    QObject::connect(clipboardCountdownTimer_, &QTimer::timeout, this, [this]()
                     {
        clipboardTimeLeft_--;
        if (clipboardTimeLeft_ <= 0) {
            clipboardCountdownTimer_->stop();
            auto *clipboard = QGuiApplication::clipboard();
            if (clipboard) {
                clipboard->clear();
            }
            window_->clipboardLabel()->hide();
        } else {
            window_->clipboardLabel()->setText(QString("Clipboard clears in: %1s").arg(clipboardTimeLeft_));
        } });

    QObject::connect(window_->entryDetail(), &EntryDetailWidget::copiedToClipboard, this, [this]()
                     {
        clipboardTimeLeft_ = 10;
        window_->clipboardLabel()->setText(QString("Clipboard clears in: %1s").arg(clipboardTimeLeft_));
        window_->clipboardLabel()->show();
        clipboardCountdownTimer_->start(); });

    idleTimer_ = new QTimer(window_);
    idleTimer_->setInterval(300000);
    idleTimer_->setSingleShot(true);
    QObject::connect(idleTimer_, &QTimer::timeout, window_, [this]()
                     { lockVault(true); });
    qApp->installEventFilter(this);

    runUnlockFlow();
}

bool MainController::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::MouseMove || event->type() == QEvent::KeyPress ||
        event->type() == QEvent::MouseButtonPress)
    {
        resetIdleTimer();
    }

    if (event->type() == QEvent::MouseButtonPress)
    {
        QMouseEvent *me = static_cast<QMouseEvent *>(event);

        if (watched == window_->groupTreeView()->viewport())
        {
            if (!window_->groupTreeView()->indexAt(me->pos()).isValid())
            {
                window_->groupTreeView()->clearSelection();
                window_->groupTreeView()->setCurrentIndex(QModelIndex());
            }
        }

        else if (watched == window_->entryListView()->viewport())
        {
            if (!window_->entryListView()->indexAt(me->pos()).isValid())
            {
                window_->entryListView()->clearSelection();
                window_->entryListView()->setCurrentIndex(QModelIndex());
            }
        }
    }

    return false;
}

void MainController::resetIdleTimer()
{
    if (idleTimer_ && vaultService_.isUnlocked())
    {
        idleTimer_->start();
    }
}

bool MainController::runUnlockFlow()
{
    if (unlockInProgress_)
    {
        return false;
    }
    unlockInProgress_ = true;

    window_->hide();

    UnlockDialog dialog(window_);
    if (dialog.exec() != QDialog::Accepted)
    {
        unlockInProgress_ = false;
        std::exit(0);
        return false;
    }

    SecureString password = dialog.takePassword();
    if (!vaultService_.openVault(dialog.path()))
    {
        QMessageBox::critical(window_, "Vault", "Failed to open vault file.");
        unlockInProgress_ = false;
        return runUnlockFlow();
    }

    bool ok = false;
    if (dialog.action() == UnlockDialog::Action::CreateNew)
    {
        ok = vaultService_.initNewVault(password);
    }
    else if (dialog.action() == UnlockDialog::Action::OpenExisting)
    {
        ok = vaultService_.unlock(password);
    }

    if (!ok)
    {
        QMessageBox::critical(window_, "Vault", "Failed to unlock vault. Incorrect password or invalid file.");
        unlockInProgress_ = false;
        return runUnlockFlow();
    }

    refreshGroups();
    resetIdleTimer();
    window_->show();
    unlockInProgress_ = false;
    return true;
}

void MainController::lockVault(bool autoLock)
{
    vaultService_.lock();
    entryModel_->setEntries({});
    groupModel_->setGroups({});
    window_->entryDetail()->clearDetails();

    clipboardCountdownTimer_->stop();
    window_->clipboardLabel()->hide();
    auto *clipboard = QGuiApplication::clipboard();
    if (clipboard)
    {
        clipboard->clear();
    }

    window_->hide();

    if (autoLock)
    {
        QMessageBox::information(nullptr, "Vault", "Vault locked due to inactivity.");
    }
    else
    {
        QMessageBox::information(nullptr, "Vault", "Vault has been securely locked.");
    }

    runUnlockFlow();
}

void MainController::refreshGroups()
{
    auto groups = vaultService_.listGroups();
    groupModel_->setGroups(groups);
    if (!groups.empty())
    {
        QModelIndex first = groupModel_->index(0, 0, QModelIndex());
        window_->groupTreeView()->setCurrentIndex(first);
    }
}

void MainController::refreshEntriesForSelectedGroup()
{
    QModelIndex current = window_->groupTreeView()->currentIndex();
    if (!current.isValid())
    {
        entryModel_->setEntries({});
        return;
    }
    const VaultGroup *group = groupModel_->groupFromIndex(current);
    if (!group)
    {
        entryModel_->setEntries({});
        return;
    }
    auto entries = vaultService_.listEntriesByGroup(group->id());
    entryModel_->setEntries(std::move(entries));
}