#include "dialogreservation.h"

#include <QComboBox>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QFormLayout>
#include <QLabel>
#include <QSpinBox>
#include <QVBoxLayout>

#include "client.h"
#include "espace.h"
#include "hotel.h"
#include "piecePrivatisable.h"
#include "reservation.h"

DialogReservation::DialogReservation(const Hotel* hotel, Reservation* aModifier,
                                     Espace* espacePreselectionne, QWidget* parent)
    : QDialog(parent),
      hotel(hotel)
{
    const bool modification = (aModifier != nullptr);
    setWindowTitle(modification ? tr("Modifier la réservation") : tr("Nouvelle réservation"));
    setMinimumWidth(420);

    // --- Espace et client ---------------------------------------------------
    // On range dans chaque entrée l'INDICE dans la liste de l'hôtel : c'est lui
    // qui permet de retrouver le pointeur dans espace() et client().
    comboEspace = new QComboBox;
    comboEspace->setObjectName("comboEspace");
    const QList<Espace*> &espaces = hotel->getEspaces();
    for (int i = 0; i < espaces.size(); ++i)
        comboEspace->addItem(espaces.at(i)->getNom(), i);

    comboClient = new QComboBox;
    comboClient->setObjectName("comboClient");
    const QList<Client*> &clients = hotel->getClients();
    for (int i = 0; i < clients.size(); ++i)
        comboClient->addItem(tr("%1 (%2)").arg(clients.at(i)->nomComplet(), clients.at(i)->getIdClient()), i);

    // --- Dates et personnes -----------------------------------------------
    dateArrivee = new QDateEdit(QDate::currentDate());
    dateArrivee->setObjectName("dateArrivee");
    dateArrivee->setCalendarPopup(true);
    dateArrivee->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));
    dateDepart = new QDateEdit(QDate::currentDate().addDays(1));
    dateDepart->setObjectName("dateDepart");
    dateDepart->setCalendarPopup(true);
    dateDepart->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));

    libelleDuree = new QLabel;
    libelleDuree->setObjectName("libelleDuree");

    spinPersonnes = new QSpinBox;
    spinPersonnes->setObjectName("spinPersonnes");
    spinPersonnes->setMinimum(1);

    auto* formulaire = new QFormLayout;
    formulaire->addRow(tr("Espace :"), comboEspace);
    formulaire->addRow(tr("Client :"), comboClient);
    formulaire->addRow(tr("Arrivée :"), dateArrivee);
    formulaire->addRow(tr("Départ :"), dateDepart);
    formulaire->addRow(QString(), libelleDuree);
    formulaire->addRow(tr("Personnes :"), spinPersonnes);

    libelleErreur = new QLabel;
    libelleErreur->setObjectName("libelleErreur");
    libelleErreur->setStyleSheet("color: #b00020;");
    libelleErreur->setWordWrap(true);
    libelleErreur->hide();

    auto* boutons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    boutons->button(QDialogButtonBox::Ok)->setText(modification ? tr("Enregistrer") : tr("Réserver"));
    boutons->button(QDialogButtonBox::Cancel)->setText(tr("Annuler"));
    connect(boutons, &QDialogButtonBox::accepted, this, &DialogReservation::accept);
    connect(boutons, &QDialogButtonBox::rejected, this, &DialogReservation::reject);

    auto* mise = new QVBoxLayout(this);
    mise->addLayout(formulaire);
    mise->addWidget(libelleErreur);
    mise->addWidget(boutons);

    // --- Valeurs initiales -------------------------------------------------
    if (modification) {
        comboEspace->setCurrentIndex(espaces.indexOf(aModifier->getEspace()));
        comboClient->setCurrentIndex(clients.indexOf(aModifier->getClient()));
        comboEspace->setEnabled(false);   // l'espace et le client ne se changent pas
        comboClient->setEnabled(false);
        dateArrivee->setDate(aModifier->getArrivee());
        dateDepart->setDate(aModifier->getDepart());
    } else if (espacePreselectionne) {
        comboEspace->setCurrentIndex(espaces.indexOf(espacePreselectionne));
    }

    connect(comboEspace, &QComboBox::currentIndexChanged, this, [this] { espaceChange(); });
    connect(dateArrivee, &QDateEdit::dateChanged, this, [this] { datesChangent(); });
    connect(dateDepart, &QDateEdit::dateChanged, this, [this] { datesChangent(); });

    espaceChange();
    if (modification)
        spinPersonnes->setValue(aModifier->getNbPersonnes());
    datesChangent();
}

Espace* DialogReservation::espace() const
{
    const int i = comboEspace->currentData().toInt();
    return comboEspace->currentIndex() >= 0 ? hotel->getEspaces().at(i) : nullptr;
}

Client* DialogReservation::client() const
{
    const int i = comboClient->currentData().toInt();
    return comboClient->currentIndex() >= 0 ? hotel->getClients().at(i) : nullptr;
}

QDate DialogReservation::arrivee() const { return dateArrivee->date(); }
QDate DialogReservation::depart() const { return dateDepart->date(); }
int DialogReservation::nbPersonnes() const { return spinPersonnes->value(); }

void DialogReservation::afficherErreur(const QString &texte)
{
    libelleErreur->setText(texte);
    libelleErreur->setVisible(!texte.isEmpty());
}

// Le nombre de personnes ne peut pas dépasser la capacité de l'espace choisi.
void DialogReservation::espaceChange()
{
    const Espace* e = espace();
    if (e)
        spinPersonnes->setMaximum(qMax(1, e->capacite()));
    datesChangent();
}

void DialogReservation::datesChangent()
{
    // Le départ est toujours au moins le lendemain de l'arrivée.
    if (dateDepart->date() <= dateArrivee->date()) {
        const QSignalBlocker bloque(dateDepart);
        dateDepart->setDate(dateArrivee->date().addDays(1));
    }
    const int n = dateArrivee->date().daysTo(dateDepart->date());
    // Une pièce privatisable se loue à la journée, une chambre ou une suite à la nuit.
    const bool journee = dynamic_cast<const PiecePrivatisable*>(espace()) != nullptr;
    libelleDuree->setText(journee ? tr("Durée : %n jour(s)", nullptr, n)
                                  : tr("Durée : %n nuit(s)", nullptr, n));
}

void DialogReservation::accept()
{
    if (!espace()) {
        afficherErreur(tr("Aucun espace disponible : créez d'abord un espace."));
        return;
    }
    if (!client()) {
        afficherErreur(tr("Aucun client : créez d'abord un client."));
        return;
    }
    if (dateDepart->date() <= dateArrivee->date()) {
        afficherErreur(tr("La date de départ doit être après la date d'arrivée."));
        return;
    }
    afficherErreur(QString());
    QDialog::accept();
}
