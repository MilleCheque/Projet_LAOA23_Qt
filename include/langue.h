#ifndef LANGUE_H
#define LANGUE_H

#include <QString>

/**
 * @author Hicham, Daouda
 * @brief Gestion de la langue de l'interface : français (langue des sources) ou anglais.
 *
 * Principe Qt classique :
 *  - tous les textes visibles sont écrits en français dans le code, entourés de tr() ;
 *  - le fichier translations/Projet_LAOA23_Qt_en.ts contient leur traduction anglaise ;
 *    CMake le compile en .qm (outil lrelease) et l'embarque dans l'exécutable (ressource
 *    « :/i18n/Projet_LAOA23_Qt_en.qm ») ;
 *  - Langue::appliquer("en") installe ce QTranslator : Qt envoie alors un évènement
 *    QEvent::LanguageChange à toutes les fenêtres, qui se retraduisent aussitôt.
 *
 * En français, on charge en plus qtbase_fr (traductions de Qt lui-même : boutons
 * « Oui/Non » des QMessageBox, boîte de fichiers...) si elle est installée avec Qt.
 *
 * Si l'outil de traduction n'était pas disponible à la compilation (module Qt
 * LinguistTools absent), l'anglais est simplement indisponible : l'application reste
 * en français, sans erreur.
 */
class Langue
{
public:
    /// Code de la langue au démarrage : choix mémorisé (QSettings), sinon langue du
    /// système (« en » si le système est en anglais, « fr » dans tous les autres cas).
    static QString codeInitial();

    /// Code de la langue actuellement appliquée (« fr » ou « en »).
    static QString codeCourant();

    /// Vrai si la traduction anglaise est embarquée dans cet exécutable.
    static bool anglaisDisponible();

    /**
     * Applique la langue « fr » ou « en ». Renvoie faux (et reste en français) si le
     * code est inconnu ou si la traduction demandée est indisponible.
     * Doit être appelée après la création de QApplication.
     */
    static bool appliquer(const QString &code);

    /// Mémorise le choix de l'utilisateur pour le prochain lancement (QSettings).
    static void memoriser(const QString &code);
};

#endif // LANGUE_H
