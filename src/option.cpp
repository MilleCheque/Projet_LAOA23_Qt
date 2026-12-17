#include "option.h"

/**
 * Partie commune à toutes les options : le prix unitaire.
 * Le calcul du montant (montant(nbNuits, nbPers)) est propre à chaque option
 * et défini dans sa classe (PetitDejeuner, Parking, PiscinePrivee, Navette).
 */

double Option::getPrix() const
{
    return prix;
}

void Option::setPrix(double nouveauPrix)
{
    prix = nouveauPrix;
}
