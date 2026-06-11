#pragma once

#include <QEvent>
#include <QSortFilterProxyModel>
#include <QTimer>

#include "ui/GroupTreeModel.h"

#include "service/VaultService.h"
#include "ui/EntryListModel.h"
#include "ui/MainWindow.h"

class MainController : public QObject
{
    Q_OBJECT

public:
    explicit MainController(MainWindow *window);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void resetIdleTimer();
    bool runUnlockFlow();
    void lockVault(bool autoLock = true);
    void refreshGroups();
    void refreshEntriesForSelectedGroup();

    MainWindow *window_ = nullptr;
    VaultService vaultService_;
    EntryListModel *entryModel_ = nullptr;
    QSortFilterProxyModel *entryProxy_ = nullptr;
    GroupTreeModel *groupModel_ = nullptr;
    QTimer *idleTimer_ = nullptr;
    QTimer *clipboardCountdownTimer_ = nullptr;
    int clipboardTimeLeft_ = 0;
    bool unlockInProgress_ = false;
};