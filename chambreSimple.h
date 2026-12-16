#ifndef CHAMBRESIMPLE_H
#define CHAMBRESIMPLE_H

#include <QString>
#include "espace.h"

/**
 * @brief Classe Chambre Simple
 * @author Daouda
 */
class ChambreSimple : public Espace
{
private:
    bool bureau;
    bool litDouble;

public:
    ChambreSimple(const QString& nom, double prix, bool bureau = false, bool litDouble = false);

    // Redéfinition obligatoire de la méthode virtuelle pure d'Espace
    int capacite() const override;

    // Getters
    bool hasBureau() const;
    bool hasLitDouble() const;

    // Setters
    void setBureau(bool bureau);
    void setLitDouble(bool litDouble);
};

#endif // CHAMBRESIMPLE_H