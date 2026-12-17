#include "dialogespace.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QStackedWidget>
#include <QVBoxLayout>

#include "chambreSimple.h"
#include "piecePrivatisable.h"
#include "suite.h"

namespace {
// Ordre des entrées de la liste « type d'espace » = ordre des pages.
const int TYPE_CHAMBRE = 0;
const int TYPE_SUITE = 1;
const int TYPE_PIECE = 2;
}

DialogEspace::DialogEspace(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Nouvel espace"));
    setMinimumWidth(440);

    // --- Partie commune : type, nom, prix ---------------------------------
    comboType = new QComboBox;
    comboType->setObjectName("comboType");
    comboType->addItems({tr("Chambre simple"), tr("Suite"), tr("Pièce privatisable")});

    editNom = new QLineEdit;
    editNom->setObjectName("editNom");

    libellePrix = new QLabel;
    spinPrix = new QDoubleSpinBox;
    spinPrix->setObjectName("spinPrix");
    spinPrix->setRange(0.0, 100000.0);
    spinPrix->setDecimals(2);
    spinPrix->setSingleStep(5.0);
    spinPrix->setSuffix(QStringLiteral(" €"));
    spinPrix->setValue(80.0);

    auto* formCommun = new QFormLayout;
    formCommun->addRow(tr("Type d'espace :"), comboType);
    formCommun->addRow(tr("Nom * :"), editNom);
    formCommun->addRow(libellePrix, spinPrix);

    // --- Page 0 : chambre simple ------------------------------------------
    caseBureau = new QCheckBox(tr("Bureau"));
    caseBureau->setObjectName("caseBureau");
    caseLitDouble = new QCheckBox(tr("Lit double"));
    caseLitDouble->setObjectName("caseLitDouble");
    auto* pageChambre = new QWidget;
    auto* mise0 = new QVBoxLayout(pageChambre);
    mise0->setContentsMargins(0, 0, 0, 0);
    mise0->addWidget(caseBureau);
    mise0->addWidget(caseLitDouble);
    mise0->addStretch();

    // --- Page 1 : suite ----------------------------------------------------
    spinCapaciteSuite = new QSpinBox;
    spinCapaciteSuite->setObjectName("spinCapaciteSuite");
    spinCapaciteSuite->setRange(1, 50);
    spinCapaciteSuite->setValue(4);
    spinPieces = new QSpinBox;
    spinPieces->setObjectName("spinPieces");
    spinPieces->setRange(1, 50);
    spinPieces->setValue(3);
    spinChambres = new QSpinBox;
    spinChambres->setObjectName("spinChambres");
    spinChambres->setRange(0, 50);
    spinChambres->setValue(2);
    spinSupplement = new QDoubleSpinBox;
    spinSupplement->setObjectName("spinSupplement");
    spinSupplement->setRange(0.0, 10000.0);
    spinSupplement->setDecimals(2);
    spinSupplement->setSuffix(tr(" € / nuit"));
    auto* pageSuite = new QWidget;
    auto* form1 = new QFormLayout(pageSuite);
    form1->setContentsMargins(0, 0, 0, 0);
    form1->addRow(tr("Capacité maximale :"), spinCapaciteSuite);
    form1->addRow(tr("Nombre de pièces :"), spinPieces);
    form1->addRow(tr("dont chambres :"), spinChambres);
    form1->addRow(tr("Supplément de service :"), spinSupplement);

    // --- Page 2 : pièce privatisable --------------------------------------
    comboTypePiece = new QComboBox;
    comboTypePiece->setObjectName("comboTypePiece");
    comboTypePiece->addItems({tr("Piscine"), tr("Salle des fêtes"), tr("Salle de réunion")});
    spinCapacitePiece = new QSpinBox;
    spinCapacitePiece->setObjectName("spinCapacitePiece");
    spinCapacitePiece->setRange(1, 2000);
    spinCapacitePiece->setValue(50);
    auto* pagePiece = new QWidget;
    auto* form2 = new QFormLayout(pagePiece);
    form2->setContentsMargins(0, 0, 0, 0);
    form2->addRow(tr("Type de pièce :"), comboTypePiece);
    form2->addRow(tr("Capacité d'accueil :"), spinCapacitePiece);

    pages = new QStackedWidget;
    pages->addWidget(pageChambre);   // index 0 = TYPE_CHAMBRE
    pages->addWidget(pageSuite);     // index 1 = TYPE_SUITE
    pages->addWidget(pagePiece);     // index 2 = TYPE_PIECE

    // --- Atouts (suite et pièce uniquement) -------------------------------
    // Même ordre que l'énumération Specificite : l'indice d'une case sert à
    // retrouver la valeur avec static_cast<Specificite>(indice).
    groupeAtouts = new QGroupBox(tr("Atouts"));
    auto* mise3 = new QHBoxLayout(groupeAtouts);
    const QStringList nomsAtouts = {tr("Piscine intégrée"), tr("Piano"), tr("Balcon"),
                                    tr("Terrasse"), tr("Salon")};
    for (const QString &nom : nomsAtouts) {
        auto* c = new QCheckBox(nom);
        casesAtouts.append(c);
        mise3->addWidget(c);
    }

    // --- Erreur et boutons -------------------------------------------------
    libelleErreur = new QLabel;
    libelleErreur->setObjectName("libelleErreur");
    libelleErreur->setStyleSheet("color: #b00020;");
    libelleErreur->setWordWrap(true);
    libelleErreur->hide();

    auto* boutons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    boutons->button(QDialogButtonBox::Ok)->setText(tr("Créer"));
    boutons->button(QDialogButtonBox::Cancel)->setText(tr("Annuler"));
    connect(boutons, &QDialogButtonBox::accepted, this, &DialogEspace::accept);
    connect(boutons, &QDialogButtonBox::rejected, this, &DialogEspace::reject);

    auto* mise = new QVBoxLayout(this);
    mise->addLayout(formCommun);
    mise->addWidget(pages);
    mise->addWidget(groupeAtouts);
    mise->addWidget(libelleErreur);
    mise->addWidget(boutons);

    connect(comboType, &QComboBox::currentIndexChanged, this, &DialogEspace::typeChange);
    typeChange(comboType->currentIndex());
}

void DialogEspace::typeChange(int type)
{
    pages->setCurrentIndex(type);
    groupeAtouts->setVisible(type != TYPE_CHAMBRE);
    libellePrix->setText(type == TYPE_PIECE ? tr("Prix par journée :") : tr("Prix par nuit :"));
    afficherErreur(QString());
    adjustSize();
}

QList<Specificite> DialogEspace::atoutsCoches() const
{
    QList<Specificite> liste;
    for (int i = 0; i < casesAtouts.size(); ++i) {
        if (casesAtouts.at(i)->isChecked())
            liste.append(static_cast<Specificite>(i));
    }
    return liste;
}

Espace* DialogEspace::creerEspace() const
{
    const QString nom = editNom->text().trimmed();
    const double prix = spinPrix->value();

    switch (comboType->currentIndex()) {
    case TYPE_CHAMBRE:
        return new ChambreSimple(nom, prix, caseBureau->isChecked(), caseLitDouble->isChecked());
    case TYPE_SUITE:
        return new Suite(nom, prix, spinCapaciteSuite->value(), spinPieces->value(),
                         spinChambres->value(), atoutsCoches(), spinSupplement->value());
    default:
        return new PiecePrivatisable(nom, prix,
                                     static_cast<TypePiece>(comboTypePiece->currentIndex()),
                                     spinCapacitePiece->value(), atoutsCoches());
    }
}

void DialogEspace::afficherErreur(const QString &texte)
{
    libelleErreur->setText(texte);
    libelleErreur->setVisible(!texte.isEmpty());
}

void DialogEspace::accept()
{
    if (editNom->text().trimmed().isEmpty()) {
        afficherErreur(tr("Le nom est obligatoire."));
        editNom->setFocus();
        return;
    }
    // Règle du diagramme : nbChambres <= nbPieces (même test que Suite::setPieces).
    if (comboType->currentIndex() == TYPE_SUITE && spinChambres->value() > spinPieces->value()) {
        afficherErreur(tr("Le nombre de chambres ne peut pas dépasser le nombre de pièces."));
        spinChambres->setFocus();
        return;
    }
    afficherErreur(QString());
    QDialog::accept();
}
