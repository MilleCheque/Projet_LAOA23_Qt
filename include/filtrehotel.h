#ifndef FILTREHOTEL_H
#define FILTREHOTEL_H

#include <QSortFilterProxyModel>
#include <QString>

/**
 * @file filtrehotel.h
 * @author Hicham, Daouda
 * @brief Filtre de recherche et tri de l'arbre de l'hôtel.
 *
 * S'intercale entre le modèle Hotel et la vue (QTreeView) :
 * @code
 *   Hotel  ->  FiltreHotel  ->  QTreeView
 * @endcode
 * Le modèle Hotel n'est jamais modifié : le filtre ne fait que MASQUER des lignes
 * et ordonner celles qui restent.
 *
 * Recherche : le texte est cherché (sans tenir compte des majuscules) dans les
 * trois colonnes. Il couvre donc le nom ou le type d'un espace
 * (« suite », « piscine »), le nom d'un client, les dates (« 12/2026 »)...
 * Une ligne est visible si
 *  - elle contient le texte, OU
 *  - l'un de ses ANCÊTRES le contient (si l'espace « Chambre 101 » est trouvé,
 *    ses réservations restent visibles), OU
 *  - l'un de ses DESCENDANTS le contient (si un client est trouvé, son espace
 *    reste visible pour garder l'arbre lisible).
 *
 * Tri : voir Hotel::data avec Qt::UserRole (nombres et dates, pas des textes formatés).
 */
class FiltreHotel : public QSortFilterProxyModel
{
public:
    explicit FiltreHotel(QObject *parent = nullptr);

    /// Définit le texte recherché (vide = tout afficher).
    void setMotif(const QString &motif);

protected:
    bool filterAcceptsRow(int ligne, const QModelIndex &parent) const override;

private:
    /// Vrai si l'une des colonnes de cette ligne de la SOURCE contient le motif.
    bool ligneCorrespond(int ligne, const QModelIndex &parent) const;

    QString motif;
};

#endif // FILTREHOTEL_H
