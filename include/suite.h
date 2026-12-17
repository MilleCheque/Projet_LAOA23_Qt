#ifndef SUITE_H
#define SUITE_H

#include <QString>
#include <QList>

#include "espace.h"
#include "types.h"   // inclusion complète : Specificite est utilisée par valeur dans QList

/**
 * @author Hicham, Daouda
 * @brief Classe concrète Suite
 *
 * Espace réservé à la nuit, qui accepte les options (comme une chambre).
 * Une suite se distingue par sa capacité propre, son nombre de pièces et de
 * chambres, ses atouts et un supplément de service facturé par nuit.
 *
 * Règles du diagramme :
 *  - nbChambres <= nbPieces (à vérifier dans le .cpp : constructeur et setPieces()) ;
 *  - séjour minimum de SEJOUR_MINIMUM nuits : sejourMinimum() redéfinit celle
 *    d'Espace ; la règle est contrôlée par Espace::peutAccueillir, donc par
 *    Hotel::ajouterReservation / modifierReservation.
 */
class Suite : public Espace
{
private:
    int capaciteMax;            ///< nombre maximal de personnes
    int nbPieces;               ///< nombre total de pièces (chambres comprises)
    int nbChambres;             ///< nombre de chambres, toujours <= nbPieces
    QList<Specificite> atouts;  ///< atouts : piano, balcon, terrasse...
    double supplementService;   ///< supplément de service, par nuit

public:
    /**
     * @param nom               nom de la suite (transmis à Espace)
     * @param prix              prix de base par nuit (transmis à Espace)
     * @param capaciteMax       nombre maximal de personnes
     * @param nbPieces          nombre de pièces
     * @param nbChambres        nombre de chambres (doit être <= nbPieces)
     * @param atouts            atouts de la suite (vide par défaut)
     * @param supplementService supplément de service par nuit (0 par défaut)
     */
    Suite(const QString &nom, double prix,
          int capaciteMax, int nbPieces, int nbChambres,
          const QList<Specificite> &atouts = QList<Specificite>(),
          double supplementService = 0.0);

    // --- Redéfinitions des méthodes virtuelles d'Espace ---

    /// Renvoie capaciteMax.
    int capacite() const override;

    /**
     * Prix du séjour. Formule proposée (à confirmer dans le .cpp) :
     * (prix + supplementService) * nbNuits.
     */
    double prixSejour(int nbNuits) const override;

    /// Durée minimale d'un séjour en suite (valeur choisie : 2 nuits, à changer ici si besoin).
    static constexpr int SEJOUR_MINIMUM = 2;
    int sejourMinimum() const override;

    // accepteOptions() n'est pas redéfinie : la version d'Espace (true) convient.

    // --- Getters ---
    int getCapaciteMax() const;
    int getNbPieces() const;
    int getNbChambres() const;
    const QList<Specificite> &getAtouts() const;
    double getSupplementService() const;
    bool hasAtout(Specificite atout) const;

    // --- Setters ---
    void setCapaciteMax(int capaciteMax);

    /**
     * Modifie nbPieces ET nbChambres ensemble, pour pouvoir contrôler
     * nbChambres <= nbPieces sans dépendre de l'ordre des deux appels.
     * @return false (et ne change rien) si la règle n'est pas respectée.
     */
    bool setPieces(int nbPieces, int nbChambres);

    void setAtouts(const QList<Specificite> &atouts);
    void setSupplementService(double supplementService);
};

#endif // SUITE_H
