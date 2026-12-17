#include "piecePrivatisable.h"

/**
 * Pièce privatisable : louée à la journée (arrivee = J, depart = J+1),
 * sans options.
 */

PiecePrivatisable::PiecePrivatisable(const QString &nom, double prix,
                                     TypePiece type, int capaciteAccueil,
                                     const QList<Specificite> &atouts)
    : Espace(nom, prix),
      type(type),
      capaciteAccueil(capaciteAccueil),
      atouts(atouts)
{
}

int PiecePrivatisable::capacite() const
{
    return capaciteAccueil;
}

// Les options sont réservées aux chambres et aux suites.
bool PiecePrivatisable::accepteOptions() const
{
    return false;
}

TypePiece PiecePrivatisable::getType() const
{
    return type;
}

int PiecePrivatisable::getCapaciteAccueil() const
{
    return capaciteAccueil;
}

const QList<Specificite> &PiecePrivatisable::getAtouts() const
{
    return atouts;
}

bool PiecePrivatisable::hasAtout(Specificite atout) const
{
    return atouts.contains(atout);
}

void PiecePrivatisable::setType(TypePiece nouveauType)
{
    type = nouveauType;
}

void PiecePrivatisable::setCapaciteAccueil(int nouvelleCapacite)
{
    capaciteAccueil = nouvelleCapacite;
}

void PiecePrivatisable::setAtouts(const QList<Specificite> &nouveauxAtouts)
{
    atouts = nouveauxAtouts;
}
