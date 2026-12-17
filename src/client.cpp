#include "client.h"

/**
 * Client de l'hôtel. Ce n'est PAS un Noeud : il n'apparaît pas dans l'arbre
 * Espace -> Réservation -> Option. La liste « reservations » est tenue à jour
 * par Hotel (ajouterReservation / supprimerElement) ; le client ne possède
 * pas ses réservations.
 */

Client::Client()
{
}

Client::Client(const QString &idClient, const QString &nom,
               const QString &prenom, const QString &email,
               const QString &telephone)
    : idClient(idClient),
      nom(nom),
      prenom(prenom),
      email(email),
      telephone(telephone)
{
}

// « Prénom Nom », sans espace en trop si l'un des deux est vide.
QString Client::nomComplet() const
{
    return (prenom + QLatin1Char(' ') + nom).trimmed();
}

QString Client::getIdClient() const { return idClient; }
QString Client::getNom() const { return nom; }
QString Client::getPrenom() const { return prenom; }
QString Client::getEmail() const { return email; }
QString Client::getTelephone() const { return telephone; }
QList<Reservation*> Client::getReservations() const { return reservations; }
int Client::getNombreReservations() const { return reservations.size(); }

void Client::setIdClient(const QString &id) { idClient = id; }
void Client::setNom(const QString &nouveauNom) { nom = nouveauNom; }
void Client::setPrenom(const QString &nouveauPrenom) { prenom = nouveauPrenom; }
void Client::setEmail(const QString &nouvelEmail) { email = nouvelEmail; }
void Client::setTelephone(const QString &nouveauTelephone) { telephone = nouveauTelephone; }

// Ne gère que la liste (pas de doublon, pas de pointeur nul) ; ne détruit rien.
void Client::ajouterReservation(Reservation* reservation)
{
    if (reservation && !reservations.contains(reservation))
        reservations.append(reservation);
}

void Client::supprimerReservation(Reservation* reservation)
{
    reservations.removeOne(reservation);
}
