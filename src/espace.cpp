#include "espace.h"
#include "reservation.h"   // inclusion complète : on appelle chevauche() et on convertit Reservation* en Noeud*

/**
 * Partie commune à tous les espaces (chambre, suite, pièce privatisable).
 * Les classes filles redéfinissent capacite() (obligatoire) et, si besoin,
 * accepteOptions() et prixSejour().
 */

// ---------------------------------------------------------------------------
// Noeud : les enfants d'un espace sont ses réservations
// ---------------------------------------------------------------------------

int Espace::nbEnfants() const
{
    return reservations.size();
}

Noeud* Espace::enfant(int i) const
{
    if (i < 0 || i >= reservations.size())
        return nullptr;          // indice invalide : jamais de plantage
    return reservations.at(i);
}

// ---------------------------------------------------------------------------
// Règles par défaut (redéfinissables)
// ---------------------------------------------------------------------------

// Par défaut, un espace accepte les options. PiecePrivatisable renvoie false.
bool Espace::accepteOptions() const
{
    return true;
}

// Par défaut : prix par nuit (ou par journée) * nombre de nuits.
// Suite redéfinit cette méthode pour ajouter son supplément de service.
double Espace::prixSejour(int nbNuits) const
{
    return prix * nbNuits;
}

/// Séjour minimum : 1 nuit pour tous les espaces, sauf redéfinition (voir Suite).
int Espace::sejourMinimum() const
{
    return 1;
}

/**
 * Vrai si aucune réservation existante ne recoupe la période [arrivee, depart[.
 * @param arrivee premier jour de la période testée (inclus)
 * @param depart  dernier jour de la période testée (exclu)
 * @param ignoree réservation à ne pas comparer. Sert à la MODIFICATION d'une
 *                réservation : sinon elle entrerait en conflit avec elle-même.
 */
bool Espace::estLibre(const QDate &arrivee, const QDate &depart, const Reservation* ignoree) const
{
    for (const Reservation* r : reservations) {
        if (r == ignoree)
            continue;
        if (r->chevauche(arrivee, depart))
            return false;
    }
    return true;
}

/**
 * Vrai si l'espace peut recevoir cette demande :
 *  - dates valides et arrivée strictement avant le départ ;
 *  - durée au moins égale à sejourMinimum() ;
 *  - au moins 1 personne et pas plus que capacite() ;
 *  - espace libre sur la période (hors réservation « ignoree »).
 */
bool Espace::peutAccueillir(const QDate &arrivee, const QDate &depart, int nbPersonnes, const Reservation* ignoree) const
{
    if (!arrivee.isValid() || !depart.isValid() || arrivee >= depart)
        return false;
    if (arrivee.daysTo(depart) < sejourMinimum())   // séjour trop court (règle des suites)
        return false;
    if (nbPersonnes < 1 || nbPersonnes > capacite())
        return false;
    return estLibre(arrivee, depart, ignoree);
}

// ---------------------------------------------------------------------------
// Gestion de la liste de réservations
// ---------------------------------------------------------------------------
// Ces deux méthodes ne gèrent QUE la liste. Elles ne détruisent rien et ne
// préviennent pas les vues Qt : c'est Hotel qui s'en charge (beginInsertRows...).

void Espace::ajouterReservation(Reservation* r)
{
    if (r && !reservations.contains(r))
        reservations.append(r);
}

void Espace::supprimerReservation(Reservation* r)
{
    reservations.removeOne(r);
}

// ---------------------------------------------------------------------------
// Getters / Setters
// ---------------------------------------------------------------------------

QString Espace::getNom() const
{
    return nom;
}

double Espace::getPrix() const
{
    return prix;
}

QList<Reservation*> Espace::getReservations() const
{
    return reservations;
}

void Espace::setNom(QString nouveauNom)
{
    nom = nouveauNom;
}

void Espace::setPrix(double nouveauPrix)
{
    prix = nouveauPrix;
}
