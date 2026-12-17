#ifndef RESERVATION_H
#define RESERVATION_H

#include <QList>
#include <QDate>

#include "noeud.h"

// Déclarations anticipées : évitent les inclusions circulaires
// (espace.h déclare déjà « class Reservation; »). Les #include complets
// de espace.h, client.h et option.h vont dans reservation.cpp.
class Espace;
class Client;
class Option;

/**
 * @author Hicham, Daouda
 * @brief Classe concrète Reservation
 *
 * Fait la liaison entre un Client et un Espace sur une période donnée.
 * Dans l'arbre exposé à Qt par Hotel : Espace -> Reservation -> Option.
 *  - son parent est l'Espace réservé (transmis à Noeud(espace)) ;
 *  - ses enfants sont ses options.
 *
 * Période : [arrivee, depart[ (le jour de départ n'est pas occupé).
 *  - chambre / suite   : nuitées, nbNuits() = nombre de nuits ;
 *  - pièce privatisable : à la journée, le jour J se note arrivee = J, depart = J+1.
 *
 * Propriété :
 *  - la Reservation est détruite par Hotel ;
 *  - elle possède ses options et les détruit dans son destructeur ;
 *  - elle ne possède NI l'espace NI le client (simples pointeurs de liaison) ;
 *  - le constructeur ne s'enregistre pas auprès de l'espace ni du client :
 *    c'est Hotel::ajouterReservation(e, r) qui le fait, après validation
 *    (chevauchement, nbPersonnes <= capacite()...).
 */
class Reservation : public Noeud
{
private:
    Espace* espace;          ///< espace réservé (aussi le parent dans l'arbre)
    Client* client;          ///< client qui réserve
    QDate arrivee;           ///< premier jour (inclus)
    QDate depart;            ///< dernier jour (exclu)
    int nbPersonnes;         ///< nombre de personnes, <= espace->capacite()
    QList<Option*> options;  ///< options choisies (enfants dans l'arbre)

public:
    /**
     * @param espace      espace réservé, devient le parent dans l'arbre
     * @param client      client qui réserve
     * @param arrivee     date d'arrivée
     * @param depart      date de départ (strictement après arrivee)
     * @param nbPersonnes nombre de personnes
     */
    Reservation(Espace* espace, Client* client,
                const QDate &arrivee, const QDate &depart, int nbPersonnes);

    /// Détruit les options de la réservation.
    ~Reservation() override;

    // --- Noeud : vraies versions, définies dans le .cpp (comme pour Espace) ---

    /// Nombre d'options de la réservation.
    int nbEnfants() const override;

    /// i-ème option (nullptr si i est hors limites).
    Noeud* enfant(int i) const override;

    // --- Méthodes métier du diagramme ---

    /// Nombre de nuits (ou de jours) : arrivee.daysTo(depart).
    int nbNuits() const;

    /**
     * Vrai si la période [arrivee, depart[ en paramètre recoupe celle de cette
     * réservation. Deux périodes qui se touchent (départ le 10, arrivée le 10)
     * ne se chevauchent pas.
     * DOIT rester const : Espace::estLibre l'appelle via un const Reservation*.
     */
    bool chevauche(const QDate &arrivee, const QDate &depart) const;

    /**
     * Montant total = espace->prixSejour(nbNuits())
     *               + somme des option->montant(nbNuits(), nbPersonnes).
     */
    double montantTotal() const;

    // --- Gestion des options ---

    /**
     * Ajoute une option à la réservation (et fait option->setParent(this)).
     * @return false, sans rien ajouter, si l'option est nulle, déjà présente,
     *         ou si l'espace n'accepte pas d'options (!espace->accepteOptions()).
     */
    bool ajouterOption(Option* option);

    /**
     * Retire l'option de la liste SANS la détruire : l'appelant (Hotel) s'en
     * charge, après avoir prévenu les vues Qt.
     * @return false si l'option n'appartenait pas à cette réservation.
     */
    bool supprimerOption(Option* option);

    // --- Getters ---
    Espace* getEspace() const;
    Client* getClient() const;
    QDate getArrivee() const;
    QDate getDepart() const;
    int getNbPersonnes() const;
    const QList<Option*> &getOptions() const;

    // --- Setters ---
    // Pas de setEspace / setClient : l'espace est le parent dans l'arbre, et
    // Hotel::modifierReservation ne modifie que les dates et le nombre de
    // personnes. La validation (chevauchement, capacité) est faite par Hotel.
    void setArrivee(const QDate &arrivee);
    void setDepart(const QDate &depart);
    void setNbPersonnes(int nbPersonnes);
};

#endif // RESERVATION_H
