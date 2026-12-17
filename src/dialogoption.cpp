#include "dialogoption.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QSpinBox>
#include <QVBoxLayout>

#include "navette.h"
#include "parking.h"
#include "petitdejeuner.h"
#include "piscineprivee.h"

namespace {
// Ordre des entrées de la liste déroulante.
const int TYPE_PETIT_DEJEUNER = 0;
const int TYPE_PARKING = 1;
const int TYPE_PISCINE = 2;
const int TYPE_NAVETTE = 3;
}

DialogOption::DialogOption(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Ajouter une option"));
    setMinimumWidth(380);

    comboType = new QComboBox;
    comboType->setObjectName("comboType");
    comboType->addItems({tr("Petit-déjeuner"), tr("Parking"), tr("Piscine privée"), tr("Navette")});

    spinPrix = new QDoubleSpinBox;
    spinPrix->setObjectName("spinPrix");
    spinPrix->setRange(0.0, 10000.0);
    spinPrix->setDecimals(2);

    spinTrajets = new QSpinBox;
    spinTrajets->setObjectName("spinTrajets");
    spinTrajets->setRange(1, 100);
    libelleTrajets = new QLabel(tr("Nombre de trajets :"));

    auto* formulaire = new QFormLayout;
    formulaire->addRow(tr("Option :"), comboType);
    formulaire->addRow(tr("Prix :"), spinPrix);
    formulaire->addRow(libelleTrajets, spinTrajets);

    libelleErreur = new QLabel;
    libelleErreur->setObjectName("libelleErreur");
    libelleErreur->setStyleSheet("color: #b00020;");
    libelleErreur->setWordWrap(true);
    libelleErreur->hide();

    auto* boutons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    boutons->button(QDialogButtonBox::Ok)->setText(tr("Ajouter"));
    boutons->button(QDialogButtonBox::Cancel)->setText(tr("Annuler"));
    connect(boutons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(boutons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto* mise = new QVBoxLayout(this);
    mise->addLayout(formulaire);
    mise->addWidget(libelleErreur);
    mise->addWidget(boutons);

    connect(comboType, &QComboBox::currentIndexChanged, this, [this] { typeChange(); });
    typeChange();
}

// Propose un prix par défaut et l'unité de facturation de chaque option
// (celle utilisée par sa méthode montant()).
void DialogOption::typeChange()
{
    const int type = comboType->currentIndex();
    switch (type) {
    case TYPE_PETIT_DEJEUNER:
        spinPrix->setSuffix(tr(" € / personne / nuit"));
        spinPrix->setValue(12.0);
        break;
    case TYPE_PARKING:
        spinPrix->setSuffix(tr(" € / nuit"));
        spinPrix->setValue(8.0);
        break;
    case TYPE_PISCINE:
        spinPrix->setSuffix(tr(" € / nuit"));
        spinPrix->setValue(30.0);
        break;
    case TYPE_NAVETTE:
        spinPrix->setSuffix(tr(" € / trajet"));
        spinPrix->setValue(15.0);
        break;
    }
    const bool navette = (type == TYPE_NAVETTE);
    libelleTrajets->setVisible(navette);
    spinTrajets->setVisible(navette);
}

Option* DialogOption::creerOption() const
{
    const double prix = spinPrix->value();
    switch (comboType->currentIndex()) {
    case TYPE_PETIT_DEJEUNER: return new PetitDejeuner(prix);
    case TYPE_PARKING:        return new Parking(prix);
    case TYPE_PISCINE:        return new PiscinePrivee(prix);
    default:                  return new Navette(prix, spinTrajets->value());
    }
}

void DialogOption::afficherErreur(const QString &texte)
{
    libelleErreur->setText(texte);
    libelleErreur->setVisible(!texte.isEmpty());
}
