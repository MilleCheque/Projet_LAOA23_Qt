#ifndef OPTION_H
#define OPTION_H

#include "noeud.h"

/**
 * @brief Calcul des options choisies et du montant
 *
 * @author Hicham
 */
class Option : public Noeud {

  protected :
    double prix;

  public :
    Option(double prix, Noeud* parent = nullptr) : Noeud(parent), prix(prix) {}
    virtual double montant(int nbNuits, int nbPers) const = 0;

    int nbEnfants() const override {return 0;}
    Noeud* enfant(int /*i*/) const override {return nullptr;}
    double getPrix() const;
    void setPrix(double);
};


#endif // OPTION_H