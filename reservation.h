#ifndef RESERVATION_H
#define RESERVATION_H

#include <QString>
#include <QList>
#include <QDate>

#include "noeud.h"

// Déclarations anticipées pour éviter les inclusions circulaires
class Chambre;
class Client;
class Option;

/**
 * @brief Classe concrète Reservation
 * @author Daouda
 */
class Reservation : public Noeud
{
private:
    Chambre* chambre;
    Client* client;
    QDate arrivee;
    QDate depart;
    int nbPersonnes;
    QList<Option*> options;

public:
    Reservation();
    Reservation(Chambre* chambre, Client* client,
                QDate arrivee, QDate depart, int nbPersonnes);

    // Méthodes métier
    int nbNuits() const;
    bool chevauche(QDate debut, QDate fin) const;
    double montantTotgetChambreal() const;

    // Getters
    Chambre* getChambre() const;
    Client* getClient() const;
    QDate getArrivee() const;
    QDate getDepart() const;
    int getNbPersonnes() const;
    QList<Option*> getOptions() const;

    // Setters & gestion des options
    void setChambre(Chambre* chambre);
    void setClient(Client* client);
    void setArrivee(QDate date);
    void setDepart(QDate date);
    void setNbPersonnes(int nombre);
    void ajouterOption(Option* option);
};

#endif // RESERVATION_H