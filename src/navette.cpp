#include "navette.h"

/**
 * Navette : montant = prix * nbTrajets (voir navette.h).
 */

int Navette::getNbTrajets() const
{
    return nbTrajets;
}

void Navette::setNbTrajets(int nouveauNbTrajets)
{
    nbTrajets = nouveauNbTrajets;
}
