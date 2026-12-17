#ifndef DIALOGRESERVATION_H
#define DIALOGRESERVATION_H

#include <QDate>
#include <QDialog>

class QComboBox;
class QDateEdit;
class QSpinBox;
class QLabel;
class Hotel;
class Espace;
class Client;
class Reservation;

/**
 * @brief Boîte de dialogue de création ou de modification d'une réservation.
 *
 * Création     : DialogReservation(hotel, nullptr, espacePreselectionne, parent)
 *                -> on choisit l'espace, le client, les dates, le nombre de personnes.
 * Modification : DialogReservation(hotel, reservation, nullptr, parent)
 *                -> l'espace et le client sont figés ; seuls les dates et le
 *                   nombre de personnes changent (comme Hotel::modifierReservation).
 *
 * Le dialogue ne fait que de la saisie : il ne crée aucune Reservation.
 * C'est MainWindow qui la crée avec les accesseurs ci-dessous, la soumet à
 * Hotel (qui vérifie chevauchement et capacité) et, en cas de refus, affiche
 * le motif ici avec afficherErreur() sans perdre la saisie.
 */
class DialogReservation : public QDialog
{
    Q_OBJECT

public:
    DialogReservation(const Hotel* hotel, Reservation* aModifier = nullptr,
                      Espace* espacePreselectionne = nullptr, QWidget* parent = nullptr);

    Espace* espace() const;
    Client* client() const;
    QDate arrivee() const;
    QDate depart() const;
    int nbPersonnes() const;

    /// Affiche un message d'erreur en rouge dans le dialogue (vide = le masque).
    void afficherErreur(const QString &texte);

    /// Valide la saisie ; ferme le dialogue seulement si elle est correcte.
    void accept() override;

private:
    /// Met à jour le maximum de personnes et l'unité de durée selon l'espace choisi.
    void espaceChange();
    /// Garde depart > arrivee et met à jour le texte de durée.
    void datesChangent();

    const Hotel* hotel;
    QComboBox* comboEspace;
    QComboBox* comboClient;
    QDateEdit* dateArrivee;
    QDateEdit* dateDepart;
    QSpinBox* spinPersonnes;
    QLabel* libelleDuree;
    QLabel* libelleErreur;
};

#endif // DIALOGRESERVATION_H
