#ifndef PISCINE_PRIVEE_H
#define PISCINE_PRIVEE_H

#include "option.h"

/**
 * @brief Option Piscine Privée avec calcul du montant
 *
 * @author Hicham
 */
class PiscinePrivee : public Option {
  public :
    PiscinePrivee(double prix, Noeud* parent = nullptr) : Option(prix, parent) {}
    double montant(int nbNuits, int /*nbPers*/) const override {return prix * nbNuits;}
};

#endif // PISCINE_PRIVEE_H