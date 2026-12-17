#include "mainwindow.h"
#include "langue.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // Nom utilisé par QSettings pour mémoriser la langue choisie (menu Langue).
    QCoreApplication::setOrganizationName(QStringLiteral("LAOA23"));
    QCoreApplication::setApplicationName(QStringLiteral("Projet_LAOA23_Qt"));

    // Langue de départ : choix mémorisé, sinon langue du système. Doit précéder la
    // création de la fenêtre pour que tous les textes soient directement dans la bonne langue.
    if (!Langue::appliquer(Langue::codeInitial()))
        Langue::appliquer(QStringLiteral("fr"));

    MainWindow w;
    w.show();
    return a.exec();
}
