#include "filtrehotel.h"

FiltreHotel::FiltreHotel(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    // Les descendants sont examinés (voir filterAcceptsRow) : à activer pour un arbre.
    setRecursiveFilteringEnabled(true);
    // Trie sur les valeurs « brutes » fournies par Hotel (nombres, dates).
    setSortRole(Qt::UserRole);
    setSortCaseSensitivity(Qt::CaseInsensitive);
    setSortLocaleAware(true);
}

void FiltreHotel::setMotif(const QString &nouveauMotif)
{
    // Qt >= 6.9 : begin/endFilterChange (invalidateFilter y est déprécié) ;
    // Qt plus ancien (école : 6.4) : invalidateFilter.
#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
    beginFilterChange();
    motif = nouveauMotif.trimmed();
    endFilterChange();    // réévalue toutes les lignes
#else
    motif = nouveauMotif.trimmed();
    invalidateFilter();   // réévalue toutes les lignes
#endif
}

bool FiltreHotel::ligneCorrespond(int ligne, const QModelIndex &parent) const
{
    const QAbstractItemModel *source = sourceModel();
    for (int colonne = 0; colonne < source->columnCount(parent); ++colonne) {
        const QString texte = source->index(ligne, colonne, parent).data(Qt::DisplayRole).toString();
        if (texte.contains(motif, Qt::CaseInsensitive))
            return true;
    }
    return false;
}

bool FiltreHotel::filterAcceptsRow(int ligne, const QModelIndex &parent) const
{
    if (motif.isEmpty())
        return true;
    if (ligneCorrespond(ligne, parent))
        return true;
    // Un ancêtre correspond : on garde tout son sous-arbre.
    for (QModelIndex ancetre = parent; ancetre.isValid(); ancetre = ancetre.parent()) {
        if (ligneCorrespond(ancetre.row(), ancetre.parent()))
            return true;
    }
    // Les descendants sont gérés par setRecursiveFilteringEnabled(true).
    return false;
}
