#ifndef PETIT_DEJEUNER_H
#define PETIT_DEJEUNER_H


#include "option.h"


/**
 * @brief Option petit dejeuner avec calcul du montant
 *
 * @author Hicham
 */
class PetitDejeuner : public Option {

  public :
    PetitDejeuner(double prix, Noeud* parent = nullptr) : Option(prix, parent) {}
    double montant(int nbNuits, int nbPers) const override {return getPrix() * nbPers * nbNuits;}

};


#endif // PETIT_DEJEUNER_H