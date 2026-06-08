#include "ui/MainWindow.h"

#include <QAbstractItemView>
#include <QHBoxLayout>
#include <QLabel>
#include <QSplitter>
#include <QVBoxLayout>
#include <QWidget>
#include <QMenu>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    setWindowTitle("Password Manager");
    resize(950, 600);

    setStyleSheet(
        "QToolBar { padding: 5px; spacing: 5px; border-bottom: 1px solid palette(mid); }"
        "QToolButton { padding: 6px 10px; border: 1px solid #cccccc; border-radius: 4px; background-color: #f8f8f8; color: #333333; font-weight: 500; }"
        "QToolButton:hover { background-color: #e8e8e8; border-color: #aaaaaa; }"
        "QToolButton:pressed { background-color: #d8d8d8; }"
        "QTreeView, QListView { border: 1px solid palette(mid); border-radius: 4px; padding: 4px; font-size: 13px; }"
        "QSplitter::handle { background-color: transparent; width: 6px; }");

    toolbar_ = addToolBar("Vault");
    toolbar_->setMovable(false);
    toolbar_->setToolButtonStyle(Qt::ToolButtonTextOnly);

    createGroupAction_ = toolbar_->addAction("New Group");
    createEntryAction_ = toolbar_->addAction("New Entry");
    toolbar_->addSeparator();
    editGroupAction_ = toolbar_->addAction("Edit Group");
    deleteGroupAction_ = toolbar_->addAction("Delete Group");
    toolbar_->addSeparator();
    editEntryAction_ = toolbar_->addAction("Edit Entry");
    deleteEntryAction_ = toolbar_->addAction("Delete Entry");

    QWidget *spacer = new QWidget();
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    toolbar_->addWidget(spacer);
    lockAction_ = toolbar_->addAction("Lock Vault");

    clipboardLabel_ = new QLabel("", this);
    clipboardLabel_->setStyleSheet("color: #d32f2f; font-weight: bold; padding-right: 10px;");
    clipboardLabel_->hide();
    statusBar()->addPermanentWidget(clipboardLabel_);

    auto *central = new QWidget(this);
    auto *rootLayout = new QVBoxLayout(central);
    auto *searchLayout = new QHBoxLayout();
    auto *contentLayout = new QHBoxLayout();
    auto *splitter = new QSplitter(Qt::Horizontal, central);

    searchEdit_ = new QLineEdit(central);
    searchEdit_->setPlaceholderText("Search entries...");
    searchEdit_->setMinimumHeight(30);
    searchClearButton_ = new QToolButton(central);
    searchClearButton_->setText("Clear");
    searchClearButton_->setMinimumHeight(30);

    entryList_ = new QListView(central);
    entryList_->setSelectionMode(QAbstractItemView::SingleSelection);
    entryList_->setAlternatingRowColors(true);
    entryList_->setSpacing(2);

    entryDetail_ = new EntryDetailWidget(central);

    groupTree_ = new QTreeView(central);
    groupTree_->setHeaderHidden(true);
    groupTree_->setSelectionMode(QAbstractItemView::SingleSelection);
    groupTree_->setAlternatingRowColors(true);

    groupTree_->setContextMenuPolicy(Qt::CustomContextMenu);
    entryList_->setContextMenuPolicy(Qt::CustomContextMenu);

    searchLayout->addWidget(searchEdit_, 1);
    searchLayout->addWidget(searchClearButton_);

    splitter->addWidget(groupTree_);
    splitter->addWidget(entryList_);
    splitter->addWidget(entryDetail_);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 2);
    splitter->setStretchFactor(2, 3);
    splitter->setHandleWidth(4);

    contentLayout->addWidget(splitter, 1);

    rootLayout->addLayout(searchLayout);
    rootLayout->addLayout(contentLayout, 1);
    central->setLayout(rootLayout);
    setCentralWidget(central);
}

QLineEdit *MainWindow::searchEdit() const { return searchEdit_; }
QToolButton *MainWindow::searchClearButton() const { return searchClearButton_; }
QAction *MainWindow::createGroupAction() const { return createGroupAction_; }
QAction *MainWindow::createEntryAction() const { return createEntryAction_; }
QAction *MainWindow::editGroupAction() const { return editGroupAction_; }
QAction *MainWindow::deleteGroupAction() const { return deleteGroupAction_; }
QAction *MainWindow::editEntryAction() const { return editEntryAction_; }
QAction *MainWindow::deleteEntryAction() const { return deleteEntryAction_; }
QAction *MainWindow::lockAction() const { return lockAction_; }
QTreeView *MainWindow::groupTreeView() const { return groupTree_; }
QListView *MainWindow::entryListView() const { return entryList_; }
EntryDetailWidget *MainWindow::entryDetail() const { return entryDetail_; }
QLabel *MainWindow::clipboardLabel() const { return clipboardLabel_; }