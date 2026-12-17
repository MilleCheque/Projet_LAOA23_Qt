#ifndef DELEGUEESPACE_H
#define DELEGUEESPACE_H

#include <QStyledItemDelegate>

/**
 * @file delegueespace.h
 * @author Hicham, Daouda
 * @brief Délégué d'édition en place des espaces dans l'arbre (nom et prix).
 *
 * Un délégué choisit le widget d'édition affiché dans une cellule (double-clic ou F2).
 *  - Nom  (colonne 0) : champ texte limité à 60 caractères ;
 *  - Prix (colonne 2) : boîte numérique 0 à 100 000, 2 décimales, suffixe « € »,
 *    donc impossible de saisir du texte ou un prix négatif.
 * Il évite d'ouvrir une boîte de dialogue pour changer un nom ou un prix.
 * La valeur saisie est transmise à Hotel::setData, qui garde le dernier mot
 * (nom vide refusé, par exemple).
 */
class DelegueEspace : public QStyledItemDelegate
{
public:
    explicit DelegueEspace(QObject *parent = nullptr);

    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &option,
                          const QModelIndex &index) const override;
    void setEditorData(QWidget *editeur, const QModelIndex &index) const override;
    void setModelData(QWidget *editeur, QAbstractItemModel *modele,
                      const QModelIndex &index) const override;
};

#endif // DELEGUEESPACE_H
