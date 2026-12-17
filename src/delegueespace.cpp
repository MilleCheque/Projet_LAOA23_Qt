#include "delegueespace.h"

#include <QDoubleSpinBox>
#include <QLineEdit>

namespace {
const int COLONNE_PRIX = 2;   // « Prix / Montant » (voir Hotel)
}

DelegueEspace::DelegueEspace(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

QWidget *DelegueEspace::createEditor(QWidget *parent, const QStyleOptionViewItem &option,
                                     const QModelIndex &index) const
{
    if (index.column() == COLONNE_PRIX) {
        auto *boite = new QDoubleSpinBox(parent);
        boite->setRange(0.0, 100000.0);
        boite->setDecimals(2);
        boite->setSingleStep(5.0);
        boite->setSuffix(QStringLiteral(" €"));
        boite->setFrame(false);
        return boite;
    }
    auto *champ = new QLineEdit(parent);
    champ->setMaxLength(60);
    champ->setFrame(false);
    Q_UNUSED(option);
    return champ;
}

void DelegueEspace::setEditorData(QWidget *editeur, const QModelIndex &index) const
{
    if (auto *boite = qobject_cast<QDoubleSpinBox *>(editeur))
        boite->setValue(index.data(Qt::EditRole).toDouble());   // Hotel fournit un nombre en EditRole
    else if (auto *champ = qobject_cast<QLineEdit *>(editeur))
        champ->setText(index.data(Qt::EditRole).toString());
}

void DelegueEspace::setModelData(QWidget *editeur, QAbstractItemModel *modele,
                                 const QModelIndex &index) const
{
    if (auto *boite = qobject_cast<QDoubleSpinBox *>(editeur)) {
        boite->interpretText();   // prend en compte une saisie non validée par Entrée
        modele->setData(index, boite->value(), Qt::EditRole);
    } else if (auto *champ = qobject_cast<QLineEdit *>(editeur)) {
        modele->setData(index, champ->text(), Qt::EditRole);
    }
}
