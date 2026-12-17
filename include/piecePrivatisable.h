#ifndef PIECEPRIVATISABLE_H
#define PIECEPRIVATISABLE_H

#include <QString>
#include <QList>

#include "espace.h"
#include "types.h"   // inclusion complète : TypePiece et Specificite sont utilisées par valeur

/**
 * @brief Classe concrète PiecePrivatisable
 *
 * Pièce louée à la journée (piscine, salle des fêtes, salle de réunion).
 * Une journée le jour J se réserve avec arrivee = J et depart = J+1 : la
 * formule habituelle (nbNuits = arrivee.daysTo(depart) = 1) fonctionne donc
 * sans cas particulier.
 *
 * Les options (petit-déjeuner, parking, navette...) sont réservées aux
 * chambres et aux suites : accepteOptions() renvoie donc false.
 */
class PiecePrivatisable : public Espace
{
private:
    TypePiece type;             ///< piscine, salle des fêtes ou salle de réunion
    int capaciteAccueil;        ///< nombre maximal de personnes accueillies
    QList<Specificite> atouts;  ///< atouts de la pièce (terrasse, piano...)

public:
    /**
     * @param nom             nom de la pièce (transmis à Espace)
     * @param prix            prix par journée (transmis à Espace)
     * @param type            type de pièce
     * @param capaciteAccueil nombre maximal de personnes
     * @param atouts          atouts de la pièce (vide par défaut)
     */
    PiecePrivatisable(const QString &nom, double prix,
                      TypePiece type, int capaciteAccueil,
                      const QList<Specificite> &atouts = QList<Specificite>());

    // --- Redéfinitions des méthodes virtuelles d'Espace ---

    /// Renvoie capaciteAccueil.
    int capacite() const override;

    /// Renvoie toujours false : pas d'options sur une pièce privatisable.
    bool accepteOptions() const override;

    // --- Getters ---
    TypePiece getType() const;
    int getCapaciteAccueil() const;
    const QList<Specificite> &getAtouts() const;
    bool hasAtout(Specificite atout) const;

    // --- Setters ---
    void setType(TypePiece type);
    void setCapaciteAccueil(int capaciteAccueil);
    void setAtouts(const QList<Specificite> &atouts);
};

#endif // PIECEPRIVATISABLE_H
