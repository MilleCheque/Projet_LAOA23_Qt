#ifndef NAVETTE_H
#define NAVETTE_H


#include "option.h"

/**
 * @brief Option Navette avec calcul du montant en fonction des trajets
 *
 * @author Hicham
 */
class Navette : public Option {
  private :
    int nbTrajets;
  public :
    Navette(double prix, int nbTrajets, Noeud* parent = nullptr) : Option(prix, parent), nbTrajets(nbTrajets) {}
    double montant(int /*nbNuits*/, int /*nbPers*/) const override {return prix * nbTrajets;}

    int getNbTrajets() const;
    void setNbTrajets(int);
};

#endif // NAVETTE_H