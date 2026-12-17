#include "chambreSimple.h"

/**
 * Chambre simple : 1 personne, réservée à la nuit, options acceptées.
 * Le prix du séjour est celui d'Espace (prix * nbNuits).
 */

ChambreSimple::ChambreSimple(const QString &nom, double prix, bool bureau, bool litDouble)
    : Espace(nom, prix),   // nom et prix sont gérés par la classe mère
      bureau(bureau),
      litDouble(litDouble)
{
}

// Une chambre simple accueille toujours 1 personne.
int ChambreSimple::capacite() const
{
    return 1;
}

bool ChambreSimple::hasBureau() const
{
    return bureau;
}

bool ChambreSimple::hasLitDouble() const
{
    return litDouble;
}

void ChambreSimple::setBureau(bool nouveauBureau)
{
    bureau = nouveauBureau;
}

void ChambreSimple::setLitDouble(bool nouveauLitDouble)
{
    litDouble = nouveauLitDouble;
}
