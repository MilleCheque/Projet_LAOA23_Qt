#include "suite.h"

#include <QtGlobal>   // qMax, qMin, qWarning

/**
 * Suite : espace réservé à la nuit, avec options.
 * Prix d'une nuit = prix de base + supplément de service.
 */

Suite::Suite(const QString &nom, double prix,
             int capaciteMax, int nbPieces, int nbChambres,
             const QList<Specificite> &atouts, double supplementService)
    : Espace(nom, prix),
      capaciteMax(capaciteMax),
      nbPieces(qMax(0, nbPieces)),
      nbChambres(qMax(0, nbChambres)),
      atouts(atouts),
      supplementService(supplementService)
{
    // Règle du diagramme : nbChambres <= nbPieces.
    // Un constructeur ne peut pas renvoyer d'erreur : on corrige et on le signale.
    // (L'interface doit valider la saisie AVANT, avec le même test que setPieces().)
    if (this->nbChambres > this->nbPieces) {
        qWarning("Suite « %s » : %d chambres pour %d pièces, ramené à %d chambres.",
                 qPrintable(nom), this->nbChambres, this->nbPieces, this->nbPieces);
        this->nbChambres = this->nbPieces;
    }
}

int Suite::capacite() const
{
    return capaciteMax;
}

int Suite::sejourMinimum() const
{
    return SEJOUR_MINIMUM;
}

// (prix + supplément de service) par nuit. À adapter ici si la règle change.
double Suite::prixSejour(int nbNuits) const
{
    return (prix + supplementService) * nbNuits;
}

int Suite::getCapaciteMax() const
{
    return capaciteMax;
}

int Suite::getNbPieces() const
{
    return nbPieces;
}

int Suite::getNbChambres() const
{
    return nbChambres;
}

const QList<Specificite> &Suite::getAtouts() const
{
    return atouts;
}

double Suite::getSupplementService() const
{
    return supplementService;
}

bool Suite::hasAtout(Specificite atout) const
{
    return atouts.contains(atout);
}

void Suite::setCapaciteMax(int nouvelleCapacite)
{
    capaciteMax = nouvelleCapacite;
}

// Change les deux valeurs ensemble : refuse (sans rien modifier) si nbChambres > nbPieces.
bool Suite::setPieces(int nouveauNbPieces, int nouveauNbChambres)
{
    if (nouveauNbPieces < 0 || nouveauNbChambres < 0 || nouveauNbChambres > nouveauNbPieces)
        return false;
    nbPieces = nouveauNbPieces;
    nbChambres = nouveauNbChambres;
    return true;
}

void Suite::setAtouts(const QList<Specificite> &nouveauxAtouts)
{
    atouts = nouveauxAtouts;
}

void Suite::setSupplementService(double nouveauSupplement)
{
    supplementService = nouveauSupplement;
}
