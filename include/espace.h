
#ifndef ESPACE_H
#define ESPACE_H

#include <QString>
#include <QList>
#include <QDate>

#include "noeud.h"


class Reservation;

/**
 * @brief Classe abstraite Espace
 *
 * @author Hicham
 */
class Espace : public Noeud
{
protected:
    QString nom;
    double prix;
    QList<Reservation*> reservations;

public:
    Espace(QString nom, double prix) : Noeud(nullptr), nom(nom), prix(prix) {}
    int nbEnfants() const override;
    Noeud* enfant(int) const override;
    virtual int capacite() const = 0 ;
    virtual bool accepteOptions() const;
    /// Durée minimale d'un séjour, en nuits (ou en jours). 1 par défaut ; Suite redéfinit (2).
    virtual int sejourMinimum() const;
    virtual double prixSejour(int nbNuits) const;
    virtual bool estLibre(const QDate &arrivee, const QDate &depart, const Reservation* ignoree = nullptr) const;
    virtual bool peutAccueillir(const QDate &arrivee, const QDate &depart, int nbPersonnes, const Reservation* ignoree = nullptr) const;

    void ajouterReservation(Reservation*);
    void supprimerReservation(Reservation*);

    // Getters
    QString getNom() const;
    double getPrix() const;
    QList<Reservation*>  getReservations() const;

    // Setters
    void setNom(QString);
    void setPrix(double);


};

#endif // ESPACE_H
