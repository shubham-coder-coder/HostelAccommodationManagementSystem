#include "ui/LoginWindow.h"

#include "database/DatabaseManager.h"
#include "services/AuthenticationService.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QFrame>
#include <QPalette>
#include <QColor>
#include <QFont>

LoginWindow::LoginWindow(DatabaseManager &db, QWidget *parent)
    : QMainWindow(parent)
    , db_(db)
    , authService_(std::make_unique<AuthenticationService>(db))
{
    setWindowTitle("Hostel Management — Login");
    resize(960, 600);
    setMinimumSize(720, 480);

    setStyleSheet(R"(
        QMainWindow {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                stop:0 #0a0e1a, stop:0.4 #121a2e, stop:1 #0d1526);
        }
        QLabel { background: transparent; color: #c5d0e0; }
        QLineEdit {
            background: rgba(0, 0, 0, 0.3);
            color: #e8eef7;
            border: 1px solid rgba(255, 255, 255, 0.14);
            border-radius: 12px;
            padding: 10px 14px;
            selection-background-color: rgba(56, 189, 248, 0.5);
        }
        QLineEdit:focus { border: 1px solid rgba(125, 211, 252, 0.7); }
        QPushButton {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                stop:0 rgba(56, 189, 248, 0.85), stop:1 rgba(99, 102, 241, 0.85));
            color: white;
            border: 1px solid rgba(125, 211, 252, 0.45);
            border-radius: 12px;
            font-weight: bold;
            padding: 10px;
        }
        QPushButton:hover {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                stop:0 #38bdf8, stop:1 #818cf8);
        }
        QPushButton:disabled { background: rgba(100, 120, 140, 0.4); border-color: transparent; }
        QFrame#glassSidebar {
            background: rgba(255, 255, 255, 0.06);
            border: 1px solid rgba(255, 255, 255, 0.12);
            border-radius: 0px;
        }
        QWidget#formPanel {
            background: rgba(255, 255, 255, 0.04);
        }
    )");

    auto *central = new QWidget(this);
    auto *root = new QHBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // Left brand panel — glass
    auto *sidebar = new QFrame(central);
    sidebar->setObjectName("glassSidebar");
    sidebar->setFixedWidth(340);

    auto *sideLayout = new QVBoxLayout(sidebar);
    sideLayout->setContentsMargins(36, 48, 36, 36);
    auto *brand = new QLabel("HOSTEL\nMANAGEMENT\nSYSTEM", sidebar);
    QFont bf = brand->font();
    bf.setBold(true);
    bf.setPointSize(20);
    brand->setFont(bf);
    brand->setStyleSheet("color: #ffffff; letter-spacing: 1px;");
    brand->setWordWrap(true);
    sideLayout->addWidget(brand);
    sideLayout->addSpacing(20);
    auto *tagline = new QLabel(
        "Student registration • Rooms • Allocation\n"
        "Payments • Complaints • Visitors • Leave",
        sidebar);
    tagline->setStyleSheet("color: rgba(200, 220, 255, 0.7);");
    tagline->setWordWrap(true);
    sideLayout->addWidget(tagline);
    sideLayout->addStretch();
    // Do not display default/demo credentials in the login interface.
    // Provision the first administrator using docs/FIRST_ADMIN_SETUP.md.

    // Right login form
    auto *formPanel = new QWidget(central);
    formPanel->setObjectName("formPanel");
    auto *formLayout = new QVBoxLayout(formPanel);
    formLayout->setContentsMargins(60, 60, 60, 40);

    auto *heading = new QLabel("Sign in", formPanel);
    QFont hf = heading->font();
    hf.setBold(true);
    hf.setPointSize(22);
    heading->setFont(hf);

    auto *sub = new QLabel("Enter your credentials to continue.", formPanel);
    sub->setStyleSheet("color: #555;");

    auto *form = new QFormLayout;
    form->setSpacing(14);
    form->setLabelAlignment(Qt::AlignLeft);

    usernameEdit_ = new QLineEdit(formPanel);
    usernameEdit_->setPlaceholderText("Username");
    usernameEdit_->setMinimumHeight(36);

    passwordEdit_ = new QLineEdit(formPanel);
    passwordEdit_->setPlaceholderText("Password");
    passwordEdit_->setEchoMode(QLineEdit::Password);
    passwordEdit_->setMinimumHeight(36);

    form->addRow("Username", usernameEdit_);
    form->addRow("Password", passwordEdit_);

    loginButton_ = new QPushButton("Login", formPanel);
    loginButton_->setMinimumHeight(42);
    // styled via window stylesheet

    errorLabel_ = new QLabel(formPanel);
    errorLabel_->setStyleSheet("color: #c0392b;");
    errorLabel_->setWordWrap(true);
    errorLabel_->hide();

    formLayout->addWidget(heading);
    formLayout->addWidget(sub);
    formLayout->addSpacing(24);
    formLayout->addLayout(form);
    formLayout->addSpacing(12);
    formLayout->addWidget(loginButton_);
    formLayout->addWidget(errorLabel_);
    formLayout->addStretch();

    root->addWidget(sidebar);
    root->addWidget(formPanel, 1);
    setCentralWidget(central);

    connect(loginButton_, &QPushButton::clicked, this, &LoginWindow::attemptLogin);
    connect(passwordEdit_, &QLineEdit::returnPressed, this, &LoginWindow::attemptLogin);
    connect(usernameEdit_, &QLineEdit::returnPressed, this, [this]() {
        passwordEdit_->setFocus();
    });
}

LoginWindow::~LoginWindow() = default;

void LoginWindow::attemptLogin()
{
    errorLabel_->hide();
    loginButton_->setEnabled(false);
    loginButton_->setText("Signing in...");

    QString error;
    auto user = authService_->login(usernameEdit_->text(), passwordEdit_->text(), &error);

    loginButton_->setEnabled(true);
    loginButton_->setText("Login");

    if (!user) {
        errorLabel_->setText(error);
        errorLabel_->show();
        passwordEdit_->clear();
        passwordEdit_->setFocus();
        return;
    }

    emit loginSucceeded();
}
