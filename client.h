#ifndef CLIENT_H
#define CLIENT_H

#include <QString>
#include <QList>

class Reservation;

/**
 * @brief Classe concrète Client
 * @author Daouda
 */
class Client
{
private:
    QString idClient;
    QString nom;
    QString prenom;
    QString email;
    QString telephone;

    QList<Reservation*> reservations;

public:
    Client();
    Client(const QString& idClient, const QString& nom,
           const QString& prenom, const QString& email,
           const QString& telephone);

    QString nomComplet() const;

    // Getters
    QString getIdClient() const;
    QString getNom() const;
    QString getPrenom() const;
    QString getEmail() const;
    QString getTelephone() const;
    QList<Reservation*> getReservations() const;
    int getNombreReservations() const;

    // Setters
    void setIdClient(const QString& id);
    void setNom(const QString& nom);
    void setPrenom(const QString& prenom);
    void setEmail(const QString& email);
    void setTelephone(const QString& telephone);

    // Gestion des réservations
    void ajouterReservation(Reservation* reservation);
    void supprimerReservation(Reservation* reservation);
};

#endif // CLIENT_H