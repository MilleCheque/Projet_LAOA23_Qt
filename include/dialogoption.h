#ifndef DIALOGOPTION_H
#define DIALOGOPTION_H

#include <QDialog>

class QComboBox;
class QDoubleSpinBox;
class QSpinBox;
class QLabel;
class Option;

/**
 * @brief Boîte de dialogue de choix d'une option à ajouter à une réservation.
 *
 * Types proposés : petit-déjeuner, parking, piscine privée, navette
 * (le nombre de trajets n'est demandé que pour la navette).
 *
 * L'appelant crée l'option avec creerOption() et la confie à
 * Hotel::ajouterOption(). Si Hotel la refuse, c'est à l'appelant de la
 * détruire (voir MainWindow::ajouterOption).
 */
class DialogOption : public QDialog
{
    Q_OBJECT

public:
    explicit DialogOption(QWidget* parent = nullptr);

    /// Crée l'option choisie. L'appelant en devient propriétaire.
    Option* creerOption() const;

    /// Affiche un message d'erreur en rouge dans le dialogue (vide = le masque).
    void afficherErreur(const QString &texte);

private:
    /// Adapte l'unité du prix et l'affichage du nombre de trajets au type choisi.
    void typeChange();

    QComboBox* comboType;
    QDoubleSpinBox* spinPrix;
    QSpinBox* spinTrajets;
    QLabel* libelleTrajets;
    QLabel* libelleErreur;
};

#endif // DIALOGOPTION_H
