#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QActionGroup>
#include <QEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QHeaderView>
#include <QMessageBox>
#include <QShortcut>
#include <QStatusBar>
#include <QTableWidgetItem>

#include "chambreSimple.h"
#include "client.h"
#include "dialogclient.h"
#include "dialogespace.h"
#include "dialogoption.h"
#include "dialogreservation.h"
#include "delegueespace.h"
#include "espace.h"
#include "filtrehotel.h"
#include "hotel.h"
#include "langue.h"
#include "navette.h"
#include "option.h"
#include "persistance.h"
#include "parking.h"
#include "petitdejeuner.h"
#include "piecePrivatisable.h"
#include "piscineprivee.h"
#include "reservation.h"
#include "suite.h"

namespace {
// Colonnes du tableau des clients.
const int COL_ID = 0;
const int COL_NOM = 1;
const int COL_PRENOM = 2;
const int COL_EMAIL = 3;
const int COL_TELEPHONE = 4;
const int COL_NB_RESERVATIONS = 5;
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , hotel(new Hotel(tr("Hôtel LAOA23"), this))
    , filtre(new FiltreHotel(this))
{
    ui->setupUi(this);
    majTitre();

    // --- Arbre : directement branché sur le modèle Hotel -------------------
    QTreeView* arbre = ui->vueHotel;
    // Hotel -> FiltreHotel (recherche + tri) -> vue. Les index de la vue sont ceux du
    // filtre : pour retrouver un élément du modèle, il faut les convertir (mapToSource).
    filtre->setSourceModel(hotel);
    arbre->setModel(filtre);
    arbre->setItemDelegate(new DelegueEspace(arbre));   // édition en place du nom et du prix
    arbre->setSortingEnabled(true);                      // clic sur un en-tête = trier
    arbre->header()->setSortIndicatorClearable(true);    // 3e clic = ordre d'origine
    arbre->sortByColumn(-1, Qt::AscendingOrder);         // au départ : ordre d'origine
    arbre->setSelectionMode(QAbstractItemView::ExtendedSelection);   // Ctrl / Maj pour plusieurs
    arbre->setSelectionBehavior(QAbstractItemView::SelectRows);
    arbre->setAlternatingRowColors(true);
    // Double-clic = modifier le nom ou le prix d'un espace (les seuls champs éditables).
    arbre->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
    arbre->header()->setStretchLastSection(false);
    arbre->header()->setSectionResizeMode(0, QHeaderView::Interactive);
    arbre->header()->setSectionResizeMode(1, QHeaderView::Stretch);
    arbre->header()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    arbre->setColumnWidth(0, 300);

    // --- Tableau des clients -----------------------------------------------
    QTableWidget* table = ui->tableClients;
    table->setColumnCount(6);
    traduireTableauClients();
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setAlternatingRowColors(true);
    table->verticalHeader()->hide();
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->horizontalHeader()->setSectionResizeMode(COL_ID, QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(COL_NB_RESERVATIONS, QHeaderView::ResizeToContents);

    // --- Boutons et menus --------------------------------------------------
    connect(ui->boutonAjouterEspace, &QPushButton::clicked, this, &MainWindow::ajouterEspace);
    connect(ui->boutonNouvelleReservation, &QPushButton::clicked, this, &MainWindow::nouvelleReservation);
    connect(ui->boutonModifierReservation, &QPushButton::clicked, this, &MainWindow::modifierReservation);
    connect(ui->boutonAjouterOption, &QPushButton::clicked, this, &MainWindow::ajouterOption);
    connect(ui->boutonSupprimer, &QPushButton::clicked, this, &MainWindow::supprimerSelection);
    connect(ui->boutonDeplier, &QPushButton::clicked, arbre, &QTreeView::expandAll);
    connect(ui->boutonReplier, &QPushButton::clicked, arbre, &QTreeView::collapseAll);
    connect(ui->boutonAjouterClient, &QPushButton::clicked, this, &MainWindow::ajouterClient);
    connect(ui->boutonModifierClient, &QPushButton::clicked, this, &MainWindow::modifierClient);
    connect(ui->tableClients, &QTableWidget::itemDoubleClicked, this, &MainWindow::modifierClient);
    connect(ui->boutonSupprimerClient, &QPushButton::clicked, this, &MainWindow::supprimerClient);
    connect(ui->champRecherche, &QLineEdit::textChanged, this, [this](const QString &texte) {
        filtre->setMotif(texte);
        if (!texte.trimmed().isEmpty())
            ui->vueHotel->expandAll();   // les résultats sont visibles sans dérouler à la main
    });
    connect(ui->actionNouveau, &QAction::triggered, this, &MainWindow::nouvelHotel);
    connect(ui->actionOuvrir, &QAction::triggered, this, &MainWindow::ouvrir);
    connect(ui->actionEnregistrer, &QAction::triggered, this, &MainWindow::enregistrer);
    connect(ui->actionEnregistrerSous, &QAction::triggered, this, &MainWindow::enregistrerSous);
    connect(ui->actionDonneesDemo, &QAction::triggered, this, &MainWindow::chargerDemo);
    connect(ui->actionQuitter, &QAction::triggered, this, &QWidget::close);

    // Menu Langue : deux actions cochables, une seule active à la fois.
    groupeLangues = new QActionGroup(this);
    groupeLangues->setExclusive(true);
    groupeLangues->addAction(ui->actionFrancais);
    groupeLangues->addAction(ui->actionAnglais);
    ui->actionFrancais->setData(QStringLiteral("fr"));
    ui->actionAnglais->setData(QStringLiteral("en"));
    ui->actionAnglais->setEnabled(Langue::anglaisDisponible());   // grisé si la traduction n'est pas embarquée
    (Langue::codeCourant() == QLatin1String("en") ? ui->actionAnglais : ui->actionFrancais)->setChecked(true);
    connect(groupeLangues, &QActionGroup::triggered, this, &MainWindow::langueChoisie);

    // Touche Suppr dans l'arbre = supprimer la sélection.
    auto* raccourciSuppr = new QShortcut(QKeySequence::Delete, arbre);
    raccourciSuppr->setContext(Qt::WidgetShortcut);
    connect(raccourciSuppr, &QShortcut::activated, this, &MainWindow::supprimerSelection);

    // Double-clic sur une réservation = la modifier.
    connect(arbre, &QTreeView::doubleClicked, this, [this](const QModelIndex &index) {
        const QModelIndex source = filtre->mapToSource(index);   // index du modèle Hotel
        if (dynamic_cast<Reservation*>(static_cast<Noeud*>(source.internalPointer())))
            modifierReservation();
    });

    // --- Réactions au modèle -----------------------------------------------
    connect(hotel, &Hotel::message, this, &MainWindow::surMessage);

    // Une insertion sous un parent : on le déplie pour voir le nouvel élément.
    connect(hotel, &QAbstractItemModel::rowsInserted, this, [this, arbre](const QModelIndex &parent) {
        if (parent.isValid())
            arbre->expand(filtre->mapFromSource(parent));
        majBoutons();
        rafraichirClients();   // le nombre de réservations d'un client a changé
    });
    connect(hotel, &QAbstractItemModel::rowsRemoved, this, [this] {
        majBoutons();
        rafraichirClients();
    });

    connect(arbre->selectionModel(), &QItemSelectionModel::selectionChanged, this, &MainWindow::majBoutons);
    connect(table, &QTableWidget::itemSelectionChanged, this, &MainWindow::majBoutons);

    rafraichirClients();
    majBoutons();
    statusBar()->showMessage(tr("Prêt. Menu Fichier → « Ouvrir… » ou « Charger des données de démonstration »."));
}

MainWindow::~MainWindow()
{
    // On détache la vue avant que le modèle (enfant de la fenêtre) ne soit détruit.
    ui->vueHotel->setModel(nullptr);
    delete ui;
}

// ===========================================================================
// Sélection
// ===========================================================================

QList<Noeud*> MainWindow::noeudsSelectionnes() const
{
    QList<Noeud*> noeuds;
    const QModelIndexList lignes = ui->vueHotel->selectionModel()->selectedRows(0);
    for (const QModelIndex &idx : lignes)
        noeuds.append(static_cast<Noeud*>(filtre->mapToSource(idx).internalPointer()));
    return noeuds;
}

Espace* MainWindow::espaceSelectionne() const
{
    const QList<Noeud*> noeuds = noeudsSelectionnes();
    Noeud* n = noeuds.isEmpty() ? nullptr : noeuds.first();
    while (n && !dynamic_cast<Espace*>(n))
        n = n->parent();           // remonte : option -> réservation -> espace
    return dynamic_cast<Espace*>(n);
}

Reservation* MainWindow::reservationSelectionnee() const
{
    const QList<Noeud*> noeuds = noeudsSelectionnes();
    return noeuds.size() == 1 ? dynamic_cast<Reservation*>(noeuds.first()) : nullptr;
}

void MainWindow::majBoutons()
{
    const Reservation* r = reservationSelectionnee();
    ui->boutonNouvelleReservation->setEnabled(!hotel->getEspaces().isEmpty() && !hotel->getClients().isEmpty());
    ui->boutonModifierReservation->setEnabled(r != nullptr);
    ui->boutonAjouterOption->setEnabled(r && r->getEspace() && r->getEspace()->accepteOptions());
    ui->boutonSupprimer->setEnabled(!noeudsSelectionnes().isEmpty());
    ui->boutonModifierClient->setEnabled(!ui->tableClients->selectedItems().isEmpty());
    ui->boutonSupprimerClient->setEnabled(!ui->tableClients->selectedItems().isEmpty());
}

void MainWindow::surMessage(const QString &texte)
{
    dernierMessage = texte;
    statusBar()->showMessage(texte, 8000);
}

// ===========================================================================
// Espaces, réservations, options
// ===========================================================================

void MainWindow::ajouterEspace()
{
    DialogEspace dlg(this);
    while (dlg.exec() == QDialog::Accepted) {
        Espace* e = dlg.creerEspace();
        dernierMessage.clear();
        if (hotel->ajouterEspace(e)) {
            statusBar()->showMessage(tr("Espace « %1 » ajouté.").arg(e->getNom()), 5000);
            return;
        }
        delete e;                       // refusé : Hotel n'en a pas pris possession
        dlg.afficherErreur(dernierMessage);   // on réaffiche le dialogue, saisie conservée
    }
}

void MainWindow::nouvelleReservation()
{
    DialogReservation dlg(hotel, nullptr, espaceSelectionne(), this);
    while (dlg.exec() == QDialog::Accepted) {
        Espace* e = dlg.espace();
        auto* r = new Reservation(e, dlg.client(), dlg.arrivee(), dlg.depart(), dlg.nbPersonnes());
        dernierMessage.clear();
        if (hotel->ajouterReservation(e, r)) {
            // Sélectionne la nouvelle réservation (dernier enfant de son espace).
            ui->champRecherche->clear();   // un filtre actif pourrait masquer la nouvelle ligne
            const QModelIndex idxEspace = hotel->index(hotel->getEspaces().indexOf(e), 0);
            ui->vueHotel->setCurrentIndex(filtre->mapFromSource(hotel->index(e->nbEnfants() - 1, 0, idxEspace)));
            statusBar()->showMessage(tr("Réservation ajoutée : %1.").arg(r->getClient()->nomComplet()), 5000);
            return;
        }
        delete r;
        dlg.afficherErreur(dernierMessage);   // ex. « déjà réservé sur cette période »
    }
}

void MainWindow::modifierReservation()
{
    Reservation* r = reservationSelectionnee();
    if (!r)
        return;
    DialogReservation dlg(hotel, r, nullptr, this);
    while (dlg.exec() == QDialog::Accepted) {
        dernierMessage.clear();
        if (hotel->modifierReservation(r, dlg.arrivee(), dlg.depart(), dlg.nbPersonnes())) {
            statusBar()->showMessage(tr("Réservation modifiée."), 5000);
            return;
        }
        dlg.afficherErreur(dernierMessage);
    }
}

void MainWindow::ajouterOption()
{
    Reservation* r = reservationSelectionnee();
    if (!r)
        return;
    DialogOption dlg(this);
    while (dlg.exec() == QDialog::Accepted) {
        Option* o = dlg.creerOption();
        dernierMessage.clear();
        if (hotel->ajouterOption(r, o)) {
            statusBar()->showMessage(tr("Option ajoutée."), 5000);
            return;
        }
        delete o;
        dlg.afficherErreur(dernierMessage);
    }
}

void MainWindow::supprimerSelection()
{
    const QModelIndexList lignes = ui->vueHotel->selectionModel()->selectedRows(0);
    if (lignes.isEmpty())
        return;

    const auto reponse = QMessageBox::question(
        this, tr("Supprimer"),
        tr("Supprimer %n élément(s) sélectionné(s) ?\n"
           "Les options d'une réservation supprimée sont supprimées avec elle.", nullptr, lignes.size()));
    if (reponse != QMessageBox::Yes)
        return;

    QModelIndexList indexModele;   // Hotel attend SES index, pas ceux du filtre
    for (const QModelIndex &idx : lignes)
        indexModele.append(filtre->mapToSource(idx));

    dernierMessage.clear();
    if (!hotel->supprimerElements(indexModele)) {
        // Au moins un élément refusé (ex. espace qui a encore des réservations).
        QMessageBox::warning(this, tr("Suppression incomplète"),
                             dernierMessage.isEmpty() ? tr("Certains éléments n'ont pas pu être supprimés.")
                                                      : dernierMessage);
    } else {
        statusBar()->showMessage(tr("Suppression effectuée."), 5000);
    }
}

// ===========================================================================
// Clients
// ===========================================================================

void MainWindow::ajouterClient()
{
    DialogClient dlg(this);
    while (dlg.exec() == QDialog::Accepted) {
        Client* c = dlg.creerClient();
        dernierMessage.clear();
        if (hotel->ajouterClient(c)) {
            rafraichirClients();   // les clients ne sont pas dans le modèle : mise à jour manuelle
            majBoutons();
            statusBar()->showMessage(tr("Client « %1 » ajouté.").arg(c->nomComplet()), 5000);
            return;
        }
        delete c;
        dlg.afficherErreur(dernierMessage);   // ex. identifiant déjà utilisé
    }
}

Client* MainWindow::clientSelectionne() const
{
    const QList<QTableWidgetItem*> selection = ui->tableClients->selectedItems();
    if (selection.isEmpty())
        return nullptr;
    // L'identifiant (colonne 0) de la ligne sélectionnée retrouve le client.
    const QString id = ui->tableClients->item(selection.first()->row(), COL_ID)->text();
    for (Client* c : hotel->getClients()) {
        if (c->getIdClient() == id)
            return c;
    }
    return nullptr;
}

void MainWindow::modifierClient()
{
    Client* c = clientSelectionne();
    if (!c)
        return;
    DialogClient dlg(this, c);   // mode modification : champs préremplis
    while (dlg.exec() == QDialog::Accepted) {
        dernierMessage.clear();
        if (hotel->modifierClient(c, dlg.nom(), dlg.prenom(), dlg.email(), dlg.telephone())) {
            rafraichirClients();
            statusBar()->showMessage(tr("Client « %1 » modifié.").arg(c->nomComplet()), 5000);
            return;
        }
        dlg.afficherErreur(dernierMessage);
    }
}

void MainWindow::supprimerClient()
{
    const QList<QTableWidgetItem*> selection = ui->tableClients->selectedItems();
    if (selection.isEmpty())
        return;

    // L'identifiant (colonne 0) de la ligne sélectionnée retrouve le client.
    const QString id = ui->tableClients->item(selection.first()->row(), COL_ID)->text();
    Client* client = nullptr;
    for (Client* c : hotel->getClients()) {
        if (c->getIdClient() == id)
            client = c;
    }
    if (!client)
        return;

    const auto reponse = QMessageBox::question(
        this, tr("Supprimer le client"), tr("Supprimer le client « %1 » ?").arg(client->nomComplet()));
    if (reponse != QMessageBox::Yes)
        return;

    dernierMessage.clear();
    if (!hotel->supprimerClient(client)) {
        // Règle du diagramme : un client ayant une réservation ne peut pas être supprimé.
        QMessageBox::warning(this, tr("Suppression impossible"), dernierMessage);
        return;
    }
    rafraichirClients();
    majBoutons();
    statusBar()->showMessage(tr("Client supprimé."), 5000);
}

void MainWindow::rafraichirClients()
{
    QTableWidget* table = ui->tableClients;
    const QList<QTableWidgetItem*> avant = table->selectedItems();
    const QString idSelectionne = avant.isEmpty() ? QString() : table->item(avant.first()->row(), COL_ID)->text();

    const QList<Client*> &clients = hotel->getClients();
    table->setRowCount(clients.size());
    for (int ligne = 0; ligne < clients.size(); ++ligne) {
        const Client* c = clients.at(ligne);
        const QStringList valeurs = {c->getIdClient(), c->getNom(), c->getPrenom(), c->getEmail(),
                                     c->getTelephone(), QString::number(c->getNombreReservations())};
        for (int col = 0; col < valeurs.size(); ++col) {
            auto* item = new QTableWidgetItem(valeurs.at(col));
            if (col == COL_NB_RESERVATIONS)
                item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
            table->setItem(ligne, col, item);   // le tableau en devient propriétaire
        }
        if (c->getIdClient() == idSelectionne)
            table->selectRow(ligne);            // on garde la sélection d'avant
    }
}

// ===========================================================================
// Données de démonstration
// ===========================================================================

/**
 * Remplit un hôtel VIDE avec quelques espaces, clients, réservations et
 * options, pour voir l'application fonctionner tout de suite. Les dates sont
 * calculées à partir d'aujourd'hui. Passe par les méthodes de Hotel : toutes
 * les règles sont donc appliquées, comme pour une saisie à la main.
 */
// ===========================================================================
// Menu Fichier : nouveau, ouvrir, enregistrer (JSON / XML)
// ===========================================================================

void MainWindow::traduireTableauClients()
{
    ui->tableClients->setHorizontalHeaderLabels({tr("Identifiant"), tr("Nom"), tr("Prénom"),
                                                 tr("E-mail"), tr("Téléphone"), tr("Réservations")});
}

// Qt envoie QEvent::LanguageChange à chaque fenêtre quand un traducteur est installé
// ou retiré (voir Langue::appliquer).
void MainWindow::changeEvent(QEvent *e)
{
    if (e->type() == QEvent::LanguageChange)
        retraduire();
    QMainWindow::changeEvent(e);
}

void MainWindow::retraduire()
{
    ui->retranslateUi(this);     // boutons, menus, onglets, info-bulles du .ui
    traduireTableauClients();    // en-têtes construits dans le code
    hotel->retraduire();         // en-têtes et textes de l'arbre
    statusBar()->clearMessage(); // un ancien message serait resté dans l'autre langue
    majTitre();
    majBoutons();
}

void MainWindow::langueChoisie(QAction *action)
{
    changerLangue(action->data().toString());
}

bool MainWindow::changerLangue(const QString &code)
{
    if (!Langue::appliquer(code)) {
        // Refus (traduction absente) : on remet la coche sur la langue réellement active.
        (Langue::codeCourant() == QLatin1String("en") ? ui->actionAnglais : ui->actionFrancais)->setChecked(true);
        return false;
    }
    (code == QLatin1String("en") ? ui->actionAnglais : ui->actionFrancais)->setChecked(true);
    Langue::memoriser(code);
    return true;
}

void MainWindow::majTitre()
{
    QString titre = tr("Gestion hôtelière – %1").arg(hotel->getNom());
    if (!fichierCourant.isEmpty())
        titre += QStringLiteral(" [%1]").arg(QFileInfo(fichierCourant).fileName());
    setWindowTitle(titre);
}

// Après un remplacement complet du contenu : le tableau des clients n'est pas
// branché sur le modèle, il faut donc le reconstruire à la main.
void MainWindow::apresChargement()
{
    ui->vueHotel->expandAll();
    rafraichirClients();
    majBoutons();
    majTitre();
}

bool MainWindow::confirmerRemplacement()
{
    if (hotel->getEspaces().isEmpty() && hotel->getClients().isEmpty())
        return true;   // rien à perdre
    const auto reponse = QMessageBox::question(
        this, tr("Remplacer l'hôtel actuel ?"),
        tr("Le contenu actuel (espaces, clients, réservations) sera remplacé.\n"
           "Les modifications non enregistrées seront perdues. Continuer ?"),
        QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel);
    return reponse == QMessageBox::Yes;
}

void MainWindow::nouvelHotel()
{
    if (!confirmerRemplacement())
        return;
    hotel->vider();
    fichierCourant.clear();
    apresChargement();
    statusBar()->showMessage(tr("Hôtel vidé."), 6000);
}

bool MainWindow::ouvrirFichier(const QString &chemin)
{
    QString erreur;
    if (!Persistance::ouvrir(*hotel, chemin, &erreur)) {
        QMessageBox::warning(this, tr("Ouverture impossible"),
                             tr("Le fichier « %1 » n'a pas pu être chargé.\n"
                                "L'hôtel actuel n'a pas été modifié.\n\n%2")
                                 .arg(QFileInfo(chemin).fileName(), erreur));
        return false;
    }
    fichierCourant = chemin;
    apresChargement();
    statusBar()->showMessage(tr("« %1 » chargé : %2 espace(s), %3 client(s), %4 réservation(s).")
                                 .arg(QFileInfo(chemin).fileName())
                                 .arg(hotel->getEspaces().size())
                                 .arg(hotel->getClients().size())
                                 .arg(hotel->getReservations().size()), 8000);
    return true;
}

bool MainWindow::enregistrerVers(const QString &chemin)
{
    QString erreur;
    if (!Persistance::enregistrer(*hotel, chemin, &erreur)) {
        QMessageBox::warning(this, tr("Enregistrement impossible"), erreur);
        return false;
    }
    fichierCourant = chemin;
    majTitre();
    statusBar()->showMessage(tr("Enregistré dans « %1 ».").arg(QFileInfo(chemin).fileName()), 6000);
    return true;
}

void MainWindow::ouvrir()
{
    if (!confirmerRemplacement())
        return;
    const QString chemin = QFileDialog::getOpenFileName(
        this, tr("Ouvrir un hôtel"), fichierCourant,
        tr("Hôtels (*.json *.xml);;Fichiers JSON (*.json);;Fichiers XML (*.xml)"));
    if (!chemin.isEmpty())
        ouvrirFichier(chemin);
}

void MainWindow::enregistrer()
{
    if (fichierCourant.isEmpty())
        enregistrerSous();   // pas encore de fichier : on le demande
    else
        enregistrerVers(fichierCourant);
}

void MainWindow::enregistrerSous()
{
    QString filtre;
    QString chemin = QFileDialog::getSaveFileName(
        this, tr("Enregistrer l'hôtel"), fichierCourant,
        tr("Fichiers JSON (*.json);;Fichiers XML (*.xml)"), &filtre);
    if (chemin.isEmpty())
        return;
    // Sans extension saisie, on ajoute celle du filtre choisi (JSON par défaut).
    const QString ext = QFileInfo(chemin).suffix().toLower();
    if (ext != QLatin1String("json") && ext != QLatin1String("xml"))
        chemin += filtre.contains(QLatin1String("*.xml")) ? QStringLiteral(".xml") : QStringLiteral(".json");
    enregistrerVers(chemin);
}

void MainWindow::chargerDemo()
{
    if (!hotel->getEspaces().isEmpty() || !hotel->getClients().isEmpty()) {
        statusBar()->showMessage(tr("Les données de démonstration ne se chargent que dans un hôtel vide."), 6000);
        return;
    }

    // --- Espaces ---
    auto* ch101 = new ChambreSimple(tr("Chambre 101"), 80.0, true, false);
    auto* ch102 = new ChambreSimple(tr("Chambre 102"), 85.0, false, true);
    auto* ch103 = new ChambreSimple(tr("Chambre 103"), 90.0, true, true);
    auto* suite = new Suite(tr("Suite royale"), 300.0, 4, 3, 2,
                            {Specificite::Piano, Specificite::Balcon, Specificite::Salon}, 50.0);
    auto* fetes = new PiecePrivatisable(tr("Salle des fêtes"), 800.0, TypePiece::SalleDeFetes, 80,
                                        {Specificite::Terrasse});
    auto* piscine = new PiecePrivatisable(tr("Piscine"), 150.0, TypePiece::Piscine, 15,
                                          {Specificite::PiscineIntegree});
    for (Espace* e : QList<Espace*>{ch101, ch102, ch103, suite, fetes, piscine})
        hotel->ajouterEspace(e);

    // --- Clients ---
    auto* marie = new Client("C001", "Dupont", "Marie", "marie.dupont@example.fr", "06 12 34 56 78");
    auto* paul = new Client("C002", "Martin", "Paul", "paul.martin@example.fr", "06 98 76 54 32");
    auto* lea = new Client("C003", "Bernard", "Léa", "lea.bernard@example.fr", "07 11 22 33 44");
    for (Client* c : QList<Client*>{marie, paul, lea})
        hotel->ajouterClient(c);

    // --- Réservations et options ---
    const QDate aujourdhui = QDate::currentDate();
    auto reserver = [&](Espace* e, Client* c, int debut, int fin, int personnes) -> Reservation* {
        auto* r = new Reservation(e, c, aujourdhui.addDays(debut), aujourdhui.addDays(fin), personnes);
        if (hotel->ajouterReservation(e, r))
            return r;
        delete r;
        return nullptr;
    };
    auto ajouter = [&](Reservation* r, Option* o) {
        if (!r || !hotel->ajouterOption(r, o))
            delete o;
    };

    Reservation* r1 = reserver(ch101, marie, 2, 5, 1);
    ajouter(r1, new PetitDejeuner(12.0));
    ajouter(r1, new Parking(8.0));
    reserver(ch101, paul, 5, 7, 1);               // départ de Marie = arrivée de Paul : autorisé
    Reservation* r3 = reserver(suite, lea, 10, 13, 3);
    ajouter(r3, new PetitDejeuner(12.0));
    ajouter(r3, new PiscinePrivee(30.0));
    ajouter(r3, new Navette(15.0, 2));
    reserver(fetes, paul, 20, 21, 60);            // à la journée : J -> J+1
    reserver(piscine, marie, 3, 4, 10);

    ui->vueHotel->expandAll();
    rafraichirClients();
    majBoutons();
    statusBar()->showMessage(tr("Données de démonstration chargées."), 6000);
}
