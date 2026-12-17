#include "reservation.h"
#include "espace.h"    // prixSejour(), accepteOptions()
#include "option.h"    // montant(), setParent()

/**
 * Une Reservation relie un Client à un Espace sur une période [arrivee, depart[.
 * Parent dans l'arbre : l'espace. Enfants : les options.
 */

Reservation::Reservation(Espace* espace, Client* client,
                         const QDate &arrivee, const QDate &depart, int nbPersonnes)
    : Noeud(espace),          // l'espace réservé est le parent dans l'arbre
      espace(espace),
      client(client),
      arrivee(arrivee),
      depart(depart),
      nbPersonnes(nbPersonnes)
{
}

// La réservation possède ses options : elle les détruit avec elle.
Reservation::~Reservation()
{
    qDeleteAll(options);
    options.clear();
}

// ---------------------------------------------------------------------------
// Noeud : les enfants d'une réservation sont ses options
// ---------------------------------------------------------------------------

int Reservation::nbEnfants() const
{
    return options.size();
}

Noeud* Reservation::enfant(int i) const
{
    if (i < 0 || i >= options.size())
        return nullptr;
    return options.at(i);
}

// ---------------------------------------------------------------------------
// Méthodes métier
// ---------------------------------------------------------------------------

// Nombre de nuits. Pour une pièce à la journée (arrivee = J, depart = J+1) : 1.
int Reservation::nbNuits() const
{
    return arrivee.daysTo(depart);
}

/**
 * Chevauchement de deux périodes [a, d[ :
 * elles se recoupent si chacune commence avant que l'autre ne se termine.
 * Un départ le 10 et une arrivée le 10 ne se chevauchent donc PAS.
 * (Les paramètres ont le même nom que les attributs : on écrit this->.)
 */
bool Reservation::chevauche(const QDate &arrivee, const QDate &depart) const
{
    return this->arrivee < depart && arrivee < this->depart;
}

// Montant total = prix du séjour de l'espace + montant de chaque option.
double Reservation::montantTotal() const
{
    if (!espace)
        return 0.0;

    const int nuits = nbNuits();
    double total = espace->prixSejour(nuits);
    for (const Option* o : options)
        total += o->montant(nuits, nbPersonnes);
    return total;
}

// ---------------------------------------------------------------------------
// Gestion des options
// ---------------------------------------------------------------------------

bool Reservation::ajouterOption(Option* option)
{
    if (!option || !espace)
        return false;
    if (!espace->accepteOptions())          // pièces privatisables : pas d'options
        return false;
    if (options.contains(option))           // déjà présente
        return false;
    // Une option appartient à au plus une réservation.
    if (option->parent() && option->parent() != this)
        return false;

    options.append(option);
    option->setParent(this);
    return true;
}

// Retire l'option de la liste SANS la détruire (Hotel s'en occupe).
bool Reservation::supprimerOption(Option* option)
{
    if (!options.removeOne(option))
        return false;
    option->setParent(nullptr);
    return true;
}

// ---------------------------------------------------------------------------
// Getters / Setters
// ---------------------------------------------------------------------------

Espace* Reservation::getEspace() const { return espace; }
Client* Reservation::getClient() const { return client; }
QDate Reservation::getArrivee() const { return arrivee; }
QDate Reservation::getDepart() const { return depart; }
int Reservation::getNbPersonnes() const { return nbPersonnes; }
const QList<Option*> &Reservation::getOptions() const { return options; }

void Reservation::setArrivee(const QDate &nouvelleArrivee) { arrivee = nouvelleArrivee; }
void Reservation::setDepart(const QDate &nouveauDepart) { depart = nouveauDepart; }
void Reservation::setNbPersonnes(int nouveauNombre) { nbPersonnes = nouveauNombre; }
