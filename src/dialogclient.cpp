#include "dialogclient.h"

#include <QDialogButtonBox>
#include <QPushButton>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QVBoxLayout>

#include "client.h"

DialogClient::DialogClient(QWidget* parent, const Client* aModifier)
    : QDialog(parent)
{
    setWindowTitle(aModifier ? tr("Modifier le client") : tr("Nouveau client"));
    setMinimumWidth(380);

    editId = new QLineEdit;
    editId->setObjectName("editId");
    editId->setPlaceholderText(tr("ex. C001"));
    editNom = new QLineEdit;
    editNom->setObjectName("editNom");
    editPrenom = new QLineEdit;
    editPrenom->setObjectName("editPrenom");
    editEmail = new QLineEdit;
    editEmail->setObjectName("editEmail");
    editTelephone = new QLineEdit;
    editTelephone->setObjectName("editTelephone");

    // Validateurs : la saisie impossible est refusée dès la frappe.
    //  - identifiant et e-mail : pas d'espace ;
    //  - nom et prénom : pas de chiffre (les tirets et apostrophes restent permis) ;
    //  - téléphone : chiffres, espaces et + ( ) . -
    editId->setValidator(new QRegularExpressionValidator(QRegularExpression(QStringLiteral("\\S*")), editId));
    editEmail->setValidator(new QRegularExpressionValidator(QRegularExpression(QStringLiteral("\\S*")), editEmail));
    editNom->setValidator(new QRegularExpressionValidator(QRegularExpression(QStringLiteral("[^0-9]*")), editNom));
    editPrenom->setValidator(new QRegularExpressionValidator(QRegularExpression(QStringLiteral("[^0-9]*")), editPrenom));
    editTelephone->setValidator(new QRegularExpressionValidator(QRegularExpression(QStringLiteral("[0-9 +().\\-]*")), editTelephone));
    editTelephone->setPlaceholderText(tr("ex. 06 12 34 56 78"));

    if (aModifier) {   // mode modification : champs préremplis, identifiant verrouillé
        editId->setText(aModifier->getIdClient());
        editId->setReadOnly(true);
        editId->setToolTip(tr("L'identifiant ne peut pas être modifié."));
        editNom->setText(aModifier->getNom());
        editPrenom->setText(aModifier->getPrenom());
        editEmail->setText(aModifier->getEmail());
        editTelephone->setText(aModifier->getTelephone());
    }

    auto* formulaire = new QFormLayout;
    formulaire->addRow(tr("Identifiant * :"), editId);
    formulaire->addRow(tr("Nom * :"), editNom);
    formulaire->addRow(tr("Prénom :"), editPrenom);
    formulaire->addRow(tr("E-mail :"), editEmail);
    formulaire->addRow(tr("Téléphone :"), editTelephone);

    libelleErreur = new QLabel;
    libelleErreur->setObjectName("libelleErreur");
    libelleErreur->setStyleSheet("color: #b00020;");
    libelleErreur->setWordWrap(true);
    libelleErreur->hide();

    auto* boutons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    boutons->button(QDialogButtonBox::Ok)->setText(tr("Valider"));
    boutons->button(QDialogButtonBox::Cancel)->setText(tr("Annuler"));
    connect(boutons, &QDialogButtonBox::accepted, this, &DialogClient::accept);
    connect(boutons, &QDialogButtonBox::rejected, this, &DialogClient::reject);

    auto* mise = new QVBoxLayout(this);
    mise->addLayout(formulaire);
    mise->addWidget(libelleErreur);
    mise->addWidget(boutons);
}

Client* DialogClient::creerClient() const
{
    return new Client(editId->text().trimmed(), editNom->text().trimmed(),
                      editPrenom->text().trimmed(), editEmail->text().trimmed(),
                      editTelephone->text().trimmed());
}

QString DialogClient::nom() const { return editNom->text().trimmed(); }
QString DialogClient::prenom() const { return editPrenom->text().trimmed(); }
QString DialogClient::email() const { return editEmail->text().trimmed(); }
QString DialogClient::telephone() const { return editTelephone->text().trimmed(); }

void DialogClient::afficherErreur(const QString &texte)
{
    libelleErreur->setText(texte);
    libelleErreur->setVisible(!texte.isEmpty());
}

void DialogClient::accept()
{
    if (editId->text().trimmed().isEmpty()) {
        afficherErreur(tr("L'identifiant est obligatoire."));
        editId->setFocus();
        return;
    }
    if (editNom->text().trimmed().isEmpty()) {
        afficherErreur(tr("Le nom est obligatoire."));
        editNom->setFocus();
        return;
    }
    // Contrôle volontairement simple : un « @ » si une adresse est saisie.
    const QString email = editEmail->text().trimmed();
    if (!email.isEmpty() && !email.contains(QLatin1Char('@'))) {
        afficherErreur(tr("L'adresse e-mail n'est pas valide."));
        editEmail->setFocus();
        return;
    }
    afficherErreur(QString());
    QDialog::accept();
}
