#ifndef PARKING_H
#define PARKING_H

#include "option.h"


/**
 * @brief Option Parking avec calcul du montant
 *
 * @author Hicham
 */
class Parking : public Option {
  public :
    Parking(double prix, Noeud* parent = nullptr) : Option(prix, parent) {}
    double montant(int nbNuits, int /*nbPers*/) const override {return prix * nbNuits;}
};

#endif // PARKING_H