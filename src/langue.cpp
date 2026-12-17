#include "langue.h"

#include <QCoreApplication>
#include <QFile>
#include <QLibraryInfo>
#include <QLocale>
#include <QSettings>
#include <QTranslator>

namespace {

const QString CODE_FR = QStringLiteral("fr");
const QString CODE_EN = QStringLiteral("en");

/// Chemin de la traduction anglaise de l'application dans les ressources
/// (créée par qt_add_translations dans CMakeLists.txt, préfixe « /i18n »).
const QString RESSOURCE_EN = QStringLiteral(":/i18n/Projet_LAOA23_Qt_en.qm");

QString &codeActuel()
{
    static QString code = CODE_FR;   // les textes du code sont en français
    return code;
}

/// Les QTranslator sont créés une seule fois, enfants de QApplication (détruits avec elle).
QTranslator *traducteur(QTranslator *&pointeur)
{
    if (!pointeur && qApp)
        pointeur = new QTranslator(qApp);
    return pointeur;
}

QTranslator *traducteurApp()  { static QTranslator *t = nullptr; return traducteur(t); }
QTranslator *traducteurQtFr() { static QTranslator *t = nullptr; return traducteur(t); }

} // namespace

bool Langue::anglaisDisponible()
{
    return QFile::exists(RESSOURCE_EN);
}

QString Langue::codeCourant()
{
    return codeActuel();
}

QString Langue::codeInitial()
{
    const QString choix = QSettings().value(QStringLiteral("langue")).toString();
    if (choix == CODE_FR || choix == CODE_EN)
        return choix;
    return QLocale::system().language() == QLocale::English ? CODE_EN : CODE_FR;
}

bool Langue::appliquer(const QString &code)
{
    if (!qApp || (code != CODE_FR && code != CODE_EN))
        return false;
    if (code == CODE_EN && !anglaisDisponible())
        return false;

    // On retire d'abord les deux traducteurs, puis on installe ceux de la langue voulue.
    QCoreApplication::removeTranslator(traducteurApp());
    QCoreApplication::removeTranslator(traducteurQtFr());

    if (code == CODE_EN) {
        if (!traducteurApp()->load(RESSOURCE_EN))
            return false;
        QCoreApplication::installTranslator(traducteurApp());
        QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedStates));
    } else {
        // Traductions de Qt lui-même (facultatives : ignorées si le fichier est absent).
        if (traducteurQtFr()->load(QLocale(QLocale::French), QStringLiteral("qtbase"), QStringLiteral("_"),
                                   QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
            QCoreApplication::installTranslator(traducteurQtFr());
        QLocale::setDefault(QLocale(QLocale::French, QLocale::France));
    }
    codeActuel() = code;
    return true;
}

void Langue::memoriser(const QString &code)
{
    QSettings().setValue(QStringLiteral("langue"), code);
}
