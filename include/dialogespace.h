#ifndef DIALOGESPACE_H
#define DIALOGESPACE_H

#include <QDialog>
#include <QList>

#include "types.h"   // Specificite (utilisée par valeur dans QList)

class QComboBox;
class QLineEdit;
class QDoubleSpinBox;
class QSpinBox;
class QCheckBox;
class QGroupBox;
class QStackedWidget;
class QLabel;
class Espace;

/**
 * @brief Boîte de dialogue de création d'un espace.
 *
 * Trois types : chambre simple, suite, pièce privatisable. La partie centrale
 * du formulaire change selon le type choisi ; le nom et le prix sont communs.
 * Les atouts (piano, balcon...) ne concernent que les suites et les pièces.
 *
 * L'appelant crée l'espace avec creerEspace() et le confie à
 * Hotel::ajouterEspace() (voir MainWindow::ajouterEspace).
 */
class DialogEspace : public QDialog
{
    Q_OBJECT

public:
    explicit DialogEspace(QWidget* parent = nullptr);

    /// Crée l'espace décrit par le formulaire. L'appelant en devient propriétaire.
    Espace* creerEspace() const;

    /// Affiche un message d'erreur en rouge dans le dialogue (vide = le masque).
    void afficherErreur(const QString &texte);

    /// Valide la saisie ; ferme le dialogue seulement si elle est correcte.
    void accept() override;

private:
    /// Atouts cochés, dans l'ordre de l'énumération Specificite.
    QList<Specificite> atoutsCoches() const;

    /// Affiche la bonne page et adapte les libellés quand le type change.
    void typeChange(int type);

    // --- Commun ---
    QComboBox* comboType;
    QLineEdit* editNom;
    QLabel* libellePrix;
    QDoubleSpinBox* spinPrix;
    QStackedWidget* pages;
    QGroupBox* groupeAtouts;
    QList<QCheckBox*> casesAtouts;
    QLabel* libelleErreur;

    // --- Page « chambre simple » ---
    QCheckBox* caseBureau;
    QCheckBox* caseLitDouble;

    // --- Page « suite » ---
    QSpinBox* spinCapaciteSuite;
    QSpinBox* spinPieces;
    QSpinBox* spinChambres;
    QDoubleSpinBox* spinSupplement;

    // --- Page « pièce privatisable » ---
    QComboBox* comboTypePiece;
    QSpinBox* spinCapacitePiece;
};

#endif // DIALOGESPACE_H
