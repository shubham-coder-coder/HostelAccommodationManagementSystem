#include "ui/StarterWindow.h"
#include "ui/StudentPortalWindow.h"

#include <QApplication>
#include "auth/AuthDialog.h"
#include "auth/UserSession.h"
#include <QFont>
#include <QMessageBox>

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    QApplication::setApplicationName("Hostel Accommodation Management System");
    QApplication::setOrganizationName("Engineering Major Project");
    QApplication::setApplicationDisplayName("HOSTEL ACCOMADATION MANAGEMENT SYSTEM");
    QApplication::setApplicationVersion("0.1.0");

    QFont applicationFont = application.font();
    applicationFont.setPointSize(10);
    application.setFont(applicationFont);

    AuthDialog login;
    if (login.exec() != QDialog::Accepted || !login.session().isValid()) {
        return 0;
    }

    if (!login.session().isValid()) {
        QMessageBox::critical(nullptr, "Access denied", "The authenticated session is invalid.");
        return 1;
    }

    // Role routing is explicit: students never instantiate the shared admin UI.
    if (login.session().isStudent()) {
        if (login.session().studentId == 0) {
            QMessageBox::critical(nullptr, "Student account not linked",
                "This account is not linked to a student record. Ask the administrator to link it before signing in.");
            return 1;
        }
        StudentPortalWindow window(login.session());
        window.show();
        return application.exec();
    }
    if (!login.session().isAdmin() && !login.session().isWarden()) {
        QMessageBox::critical(nullptr, "Access denied", "The authenticated role is not authorised to open this application.");
        return 1;
    }
    StarterWindow window(login.session());
    window.show();
    return application.exec();
}
