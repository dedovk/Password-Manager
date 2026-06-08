#pragma once

#include <QLineEdit>
#include <QListView>
#include <QMainWindow>
#include <QStatusBar>
#include <QToolBar>
#include <QTreeView>
#include <QToolButton>
#include <QLabel>

#include "ui/EntryDetailWidget.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

    QLineEdit *searchEdit() const;
    QToolButton *searchClearButton() const;
    QAction *createGroupAction() const;
    QAction *createEntryAction() const;
    QAction *editGroupAction() const;
    QAction *deleteGroupAction() const;
    QAction *editEntryAction() const;
    QAction *deleteEntryAction() const;
    QAction *lockAction() const;
    QTreeView *groupTreeView() const;
    QListView *entryListView() const;
    EntryDetailWidget *entryDetail() const;
    QLabel *clipboardLabel() const;

private:
    QLineEdit *searchEdit_ = nullptr;
    QToolButton *searchClearButton_ = nullptr;
    QToolBar *toolbar_ = nullptr;
    QAction *createGroupAction_ = nullptr;
    QAction *createEntryAction_ = nullptr;
    QAction *editGroupAction_ = nullptr;
    QAction *deleteGroupAction_ = nullptr;
    QAction *editEntryAction_ = nullptr;
    QAction *deleteEntryAction_ = nullptr;
    QAction *lockAction_ = nullptr;
    QTreeView *groupTree_ = nullptr;
    QListView *entryList_ = nullptr;
    EntryDetailWidget *entryDetail_ = nullptr;
    QLabel *clipboardLabel_ = nullptr;
};