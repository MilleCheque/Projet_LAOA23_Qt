#include "hotel.h"

#include <QCoreApplication>
#include <QLocale>

#include "espace.h"
#include "chambreSimple.h"
#include "suite.h"
#include "piecePrivatisable.h"
#include "client.h"
#include "reservation.h"
#include "option.h"
#include "navette.h"
#include "parking.h"
#include "petitdejeuner.h"
#include "piscineprivee.h"

/**
 * Hotel est un QAbstractItemModel : il expose à Qt (QTreeView...) l'arbre
 *
 *      (racine invisible)
 *       ├── Espace            <- ligne de niveau 1
 *       │    └── Reservation  <- enfants d'un espace
 *       │         └── Option  <- enfants d'une réservation
 *
 * Chaque QModelIndex contient un pointeur Noeud* (internalPointer) : c'est le
 * rôle de la classe Noeud. Les clients ne sont pas dans l'arbre.
 *
 * Colonnes : 0 « Élément », 1 « Détails », 2 « Prix / Montant ».
 *  - Espace      : nom | type, capacité, atouts | prix par nuit (ou journée)
 *  - Reservation : client | période, nuits, personnes | montant total
 *  - Option      : type d'option | prix unitaire | montant pour la réservation
 *
 * Règle d'or Qt : toute modification de l'arbre est encadrée par
 * beginInsertRows/endInsertRows (ou beginRemoveRows/endRemoveRows) pour que
 * les vues restent cohérentes. Seul Hotel modifie les listes.
 *
 * Propriété : Hotel détruit ses espaces, clients et réservations.
 * Les ajouter* renvoient false SANS prendre possession de l'objet : l'appelant
 * doit alors le détruire lui-même.
 */

namespace {

const int COL_ELEMENT = 0;
const int COL_DETAILS = 1;
const int COL_MONTANT = 2;
const int NB_COLONNES = 3;

// ---------------------------------------------------------------------------
// Fonctions utilitaires locales à ce fichier (non déclarées dans hotel.h)
// ---------------------------------------------------------------------------

/// Numéro de ligne d'un noeud parmi les enfants de son parent (-1 si introuvable).
int ligneDe(const Noeud* n, const QList<Espace*> &espaces)
{
    if (!n)
        return -1;
    const Noeud* p = n->parent();
    if (!p)   // pas de parent : c'est un espace, de niveau 1
        return espaces.indexOf(const_cast<Espace*>(dynamic_cast<const Espace*>(n)));
    for (int i = 0; i < p->nbEnfants(); ++i) {
        if (p->enfant(i) == n)
            return i;
    }
    return -1;
}

/// QModelIndex d'un noeud (invalide si le noeud n'est pas dans l'arbre).
QModelIndex indexDe(const Hotel* h, const Noeud* n, int colonne = 0)
{
    const int ligne = ligneDe(n, h->getEspaces());
    if (ligne < 0)
        return QModelIndex();
    const Noeud* p = n->parent();
    return h->index(ligne, colonne, p ? indexDe(h, p, 0) : QModelIndex());
}

/// Prévient les vues que la ligne d'un noeud a changé.
void notifier(Hotel* h, const Noeud* n)
{
    const QModelIndex debut = indexDe(h, n, COL_ELEMENT);
    if (debut.isValid())
        Q_EMIT h->dataChanged(debut, indexDe(h, n, NB_COLONNES - 1));
}

/// Idem pour le noeud et tous ses descendants (ex. : le prix d'un espace
/// change, donc les montants de ses réservations et options aussi).
void notifierArbre(Hotel* h, const Noeud* n)
{
    notifier(h, n);
    for (int i = 0; i < n->nbEnfants(); ++i)
        notifierArbre(h, n->enfant(i));
}

QString formatMontant(double valeur)
{
    //: Nom de la locale (ex. fr_FR, en_US) qui sert à écrire les montants : « 1 278,00 € » en français, « 1,278.00 € » en anglais.
    const QLocale locale(QCoreApplication::translate("Hotel", "fr_FR"));
    return locale.toString(valeur, 'f', 2) + QStringLiteral(" €");
}

QString nomAtout(Specificite s)
{
    switch (s) {
    case Specificite::PiscineIntegree: return QCoreApplication::translate("Hotel", "piscine intégrée");
    case Specificite::Piano:           return QCoreApplication::translate("Hotel", "piano");
    case Specificite::Balcon:          return QCoreApplication::translate("Hotel", "balcon");
    case Specificite::Terrasse:        return QCoreApplication::translate("Hotel", "terrasse");
    case Specificite::Salon:           return QCoreApplication::translate("Hotel", "salon");
    }
    return QString();
}

QString listeAtouts(const QList<Specificite> &atouts)
{
    QStringList noms;
    for (Specificite s : atouts)
        noms << nomAtout(s);
    return noms.join(QStringLiteral(", "));
}

QString nomTypePiece(TypePiece t)
{
    switch (t) {
    case TypePiece::Piscine:        return QCoreApplication::translate("Hotel", "Piscine");
    case TypePiece::SalleDeFetes:   return QCoreApplication::translate("Hotel", "Salle des fêtes");
    case TypePiece::SalleDeReunion: return QCoreApplication::translate("Hotel", "Salle de réunion");
    }
    return QString();
}

/// Texte de la colonne « Détails » d'un espace.
QString detailsEspace(const Espace* e)
{
    QStringList parties;
    if (const auto* c = dynamic_cast<const ChambreSimple*>(e)) {
        parties << QCoreApplication::translate("Hotel", "Chambre simple");
        if (c->hasBureau())
            parties << QCoreApplication::translate("Hotel", "bureau");
        if (c->hasLitDouble())
            parties << QCoreApplication::translate("Hotel", "lit double");
    } else if (const auto* s = dynamic_cast<const Suite*>(e)) {
        parties << QCoreApplication::translate("Hotel", "Suite")
                << QCoreApplication::translate("Hotel", "%1 pers.").arg(s->capacite())
                << QCoreApplication::translate("Hotel", "%1 pièces dont %2 chambres")
                       .arg(s->getNbPieces()).arg(s->getNbChambres());
        if (!s->getAtouts().isEmpty())
            parties << listeAtouts(s->getAtouts());
        return parties.join(QStringLiteral(" · "));
    } else if (const auto* p = dynamic_cast<const PiecePrivatisable*>(e)) {
        parties << nomTypePiece(p->getType())
                << QCoreApplication::translate("Hotel", "%1 pers.").arg(p->capacite());
        if (!p->getAtouts().isEmpty())
            parties << listeAtouts(p->getAtouts());
        return parties.join(QStringLiteral(" · "));
    }
    return parties.join(QStringLiteral(" · "));
}

/// Nom affiché d'une option, selon son type.
QString libelleOption(const Option* o)
{
    if (const auto* n = dynamic_cast<const Navette*>(o))
        return QCoreApplication::translate("Hotel", "Navette (%1 trajets)").arg(n->getNbTrajets());
    if (dynamic_cast<const PetitDejeuner*>(o))
        return QCoreApplication::translate("Hotel", "Petit-déjeuner");
    if (dynamic_cast<const Parking*>(o))
        return QCoreApplication::translate("Hotel", "Parking");
    if (dynamic_cast<const PiscinePrivee*>(o))
        return QCoreApplication::translate("Hotel", "Piscine privée");
    return QCoreApplication::translate("Hotel", "Option");
}

/// Pourquoi une demande de réservation est refusée (chaîne vide si elle est acceptée).
/// L'autorité reste Espace::peutAccueillir ; le reste ne sert qu'à choisir le message.
QString erreurCreneau(const Espace* e, const QDate &arrivee, const QDate &depart,
                      int nbPersonnes, const Reservation* ignoree)
{
    if (e->peutAccueillir(arrivee, depart, nbPersonnes, ignoree))
        return QString();
    if (!arrivee.isValid() || !depart.isValid())
        return QCoreApplication::translate("Hotel", "Dates invalides.");
    if (arrivee >= depart)
        return QCoreApplication::translate("Hotel", "La date de départ doit être après la date d'arrivée.");
    if (arrivee.daysTo(depart) < e->sejourMinimum())
        return QCoreApplication::translate("Hotel", "« %1 » demande un séjour minimum de %2 nuits.")
                   .arg(e->getNom()).arg(e->sejourMinimum());
    if (nbPersonnes < 1)
        return QCoreApplication::translate("Hotel", "Il faut au moins une personne.");
    if (nbPersonnes > e->capacite())
        return QCoreApplication::translate("Hotel", "« %1 » accueille %2 personne(s) au maximum.")
                   .arg(e->getNom()).arg(e->capacite());
    return QCoreApplication::translate("Hotel", "« %1 » est déjà réservé sur cette période.").arg(e->getNom());
}

} // namespace

// ===========================================================================
// Construction / destruction
// ===========================================================================

Hotel::Hotel(const QString &nom, QObject *parent)
    : QAbstractItemModel(parent),
      nom(nom)
{
}

// Les réservations d'abord (elles détruisent leurs options), puis les espaces
// et les clients. Aucun de ces destructeurs ne touche aux autres objets.
Hotel::~Hotel()
{
    qDeleteAll(reservations);
    reservations.clear();
    qDeleteAll(espaces);
    espaces.clear();
    qDeleteAll(clients);
    clients.clear();
}

// Détruit tout le contenu, dans le même ordre que le destructeur.
void Hotel::vider()
{
    beginResetModel();
    qDeleteAll(reservations);
    reservations.clear();
    qDeleteAll(espaces);
    espaces.clear();
    qDeleteAll(clients);
    clients.clear();
    endResetModel();
}

// Prend possession du contenu de « autre » après avoir détruit le nôtre.
// Les pointeurs entre objets (réservation -> espace, client) restent valables :
// seuls les propriétaires changent.
void Hotel::remplacerContenuPar(Hotel &autre)
{
    if (&autre == this)
        return;

    beginResetModel();
    qDeleteAll(reservations);
    qDeleteAll(espaces);
    qDeleteAll(clients);

    nom = autre.nom;
    espaces = autre.espaces;
    clients = autre.clients;
    reservations = autre.reservations;

    autre.espaces.clear();
    autre.clients.clear();
    autre.reservations.clear();
    endResetModel();
}

// ===========================================================================
// Interface QAbstractItemModel
// ===========================================================================

QModelIndex Hotel::index(int row, int column, const QModelIndex &parent) const
{
    if (!hasIndex(row, column, parent))
        return QModelIndex();

    if (!parent.isValid())   // niveau 1 : les espaces
        return createIndex(row, column, static_cast<Noeud*>(espaces.at(row)));

    const Noeud* p = static_cast<const Noeud*>(parent.internalPointer());
    Noeud* enfant = p ? p->enfant(row) : nullptr;
    return enfant ? createIndex(row, column, enfant) : QModelIndex();
}

QModelIndex Hotel::parent(const QModelIndex &child) const
{
    if (!child.isValid())
        return QModelIndex();

    const Noeud* n = static_cast<const Noeud*>(child.internalPointer());
    const Noeud* p = n ? n->parent() : nullptr;
    if (!p)                       // un espace n'a pas de parent : niveau 1
        return QModelIndex();

    const int ligne = ligneDe(p, espaces);
    if (ligne < 0)
        return QModelIndex();
    return createIndex(ligne, 0, const_cast<Noeud*>(p));
}

int Hotel::rowCount(const QModelIndex &parent) const
{
    if (parent.column() > 0)      // seule la colonne 0 porte des enfants
        return 0;
    if (!parent.isValid())
        return espaces.size();
    const Noeud* n = static_cast<const Noeud*>(parent.internalPointer());
    return n ? n->nbEnfants() : 0;
}

int Hotel::columnCount(const QModelIndex &) const
{
    return NB_COLONNES;
}

QVariant Hotel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid())
        return QVariant();

    const int colonne = index.column();

    if (role == Qt::TextAlignmentRole)
        return int((colonne == COL_MONTANT ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter);
    // Qt::UserRole : valeur utilisée pour TRIER (nombres et dates, pas les textes
    // formatés : « 1 278,00 € » ne se trie pas comme un nombre).
    if (role == Qt::UserRole) {
        const Noeud* n = static_cast<const Noeud*>(index.internalPointer());
        if (const auto* e = dynamic_cast<const Espace*>(n)) {
            if (colonne == COL_ELEMENT) return e->getNom();
            if (colonne == COL_DETAILS) return detailsEspace(e);
            return e->getPrix();
        }
        if (const auto* r = dynamic_cast<const Reservation*>(n)) {
            if (colonne == COL_ELEMENT) return r->getClient() ? r->getClient()->nomComplet() : QString();
            if (colonne == COL_DETAILS) return r->getArrivee();      // ordre chronologique
            return r->montantTotal();
        }
        if (const auto* o = dynamic_cast<const Option*>(n)) {
            const auto* r = dynamic_cast<const Reservation*>(o->parent());
            if (colonne == COL_ELEMENT) return libelleOption(o);
            if (colonne == COL_DETAILS) return o->getPrix();
            return r ? o->montant(r->nbNuits(), r->getNbPersonnes()) : 0.0;
        }
        return QVariant();
    }

    if (role != Qt::DisplayRole && role != Qt::EditRole)
        return QVariant();

    const Noeud* n = static_cast<const Noeud*>(index.internalPointer());

    // --- Espace ------------------------------------------------------------
    if (const auto* e = dynamic_cast<const Espace*>(n)) {
        switch (colonne) {
        case COL_ELEMENT: return e->getNom();
        case COL_DETAILS: return detailsEspace(e);
        case COL_MONTANT: // l'éditeur reçoit un nombre, la vue un texte formaté
            return role == Qt::EditRole ? QVariant(e->getPrix()) : QVariant(formatMontant(e->getPrix()));
        }
    }

    // --- Réservation -------------------------------------------------------
    if (const auto* r = dynamic_cast<const Reservation*>(n)) {
        switch (colonne) {
        case COL_ELEMENT:
            return r->getClient() ? r->getClient()->nomComplet() : QStringLiteral("—");
        case COL_DETAILS:
            // Pièce privatisable : louée à la journée -> « jour(s) » ; sinon « nuit(s) ».
            return (dynamic_cast<const PiecePrivatisable*>(r->getEspace())
                        ? QCoreApplication::translate("Hotel", "du %1 au %2 · %n jour(s) · %3 pers.", nullptr, r->nbNuits())
                        : QCoreApplication::translate("Hotel", "du %1 au %2 · %n nuit(s) · %3 pers.", nullptr, r->nbNuits()))
                .arg(r->getArrivee().toString(QStringLiteral("dd/MM/yyyy")),
                     r->getDepart().toString(QStringLiteral("dd/MM/yyyy")))
                .arg(r->getNbPersonnes());
        case COL_MONTANT:
            return formatMontant(r->montantTotal());
        }
    }

    // --- Option ------------------------------------------------------------
    if (const auto* o = dynamic_cast<const Option*>(n)) {
        switch (colonne) {
        case COL_ELEMENT: return libelleOption(o);
        case COL_DETAILS: return QCoreApplication::translate("Hotel", "prix unitaire : %1").arg(formatMontant(o->getPrix()));
        case COL_MONTANT: {
            const auto* r = dynamic_cast<const Reservation*>(o->parent());
            return r ? QVariant(formatMontant(o->montant(r->nbNuits(), r->getNbPersonnes()))) : QVariant();
        }
        }
    }

    return QVariant();
}

/**
 * Seule l'édition d'un espace est prévue : son nom (colonne 0) et son prix
 * (colonne 2). Le reste se modifie par les méthodes de Hotel (dates,
 * personnes...) qui valident les règles.
 */
bool Hotel::setData(const QModelIndex &index, const QVariant &value, int role)
{
    if (!index.isValid() || role != Qt::EditRole)
        return false;

    auto* e = dynamic_cast<Espace*>(static_cast<Noeud*>(index.internalPointer()));
    if (!e)
        return false;

    if (index.column() == COL_ELEMENT) {
        const QString nouveauNom = value.toString().trimmed();
        if (nouveauNom.isEmpty()) {
            Q_EMIT message(tr("Le nom ne peut pas être vide."));
            return false;
        }
        e->setNom(nouveauNom);
        notifier(this, e);
        return true;
    }

    if (index.column() == COL_MONTANT) {
        bool ok = false;
        const double prix = value.toDouble(&ok);
        if (!ok || prix < 0) {
            Q_EMIT message(tr("Le prix doit être un nombre positif ou nul."));
            return false;
        }
        e->setPrix(prix);
        notifierArbre(this, e);   // les montants des réservations et options changent aussi
        return true;
    }

    return false;
}

Qt::ItemFlags Hotel::flags(const QModelIndex &index) const
{
    if (!index.isValid())
        return Qt::NoItemFlags;

    Qt::ItemFlags f = Qt::ItemIsEnabled | Qt::ItemIsSelectable;
    const auto* e = dynamic_cast<const Espace*>(static_cast<const Noeud*>(index.internalPointer()));
    if (e && (index.column() == COL_ELEMENT || index.column() == COL_MONTANT))
        f |= Qt::ItemIsEditable;
    return f;
}

void Hotel::retraduire()
{
    // Les textes affichés dépendent de la langue : on prévient les vues pour qu'elles les relisent.
    Q_EMIT headerDataChanged(Qt::Horizontal, 0, NB_COLONNES - 1);
    for (Espace* e : std::as_const(espaces))
        notifierArbre(this, e);
}

QVariant Hotel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole)
        return QVariant();

    switch (section) {
    case COL_ELEMENT: return tr("Élément");
    case COL_DETAILS: return tr("Détails");
    case COL_MONTANT: return tr("Prix / Montant");
    }
    return QVariant();
}

// ===========================================================================
// Ajouts
// ===========================================================================

bool Hotel::ajouterEspace(Espace* e)
{
    if (!e || e->getNom().trimmed().isEmpty()) {
        Q_EMIT message(tr("Un espace doit avoir un nom."));
        return false;
    }
    if (espaces.contains(e))
        return false;

    const int ligne = espaces.size();
    beginInsertRows(QModelIndex(), ligne, ligne);
    espaces.append(e);
    endInsertRows();
    return true;
}

// Les clients ne sont pas dans l'arbre : pas de beginInsertRows.
bool Hotel::ajouterClient(Client* c)
{
    if (!c || c->getIdClient().trimmed().isEmpty()) {
        Q_EMIT message(tr("Un client doit avoir un identifiant."));
        return false;
    }
    if (clients.contains(c))
        return false;
    for (const Client* autre : clients) {
        if (autre->getIdClient() == c->getIdClient()) {
            Q_EMIT message(tr("L'identifiant « %1 » est déjà utilisé.").arg(c->getIdClient()));
            return false;
        }
    }
    clients.append(c);
    return true;
}

// Règle du diagramme : un client ayant une réservation ne peut pas être supprimé.
// On cherche dans les réservations de l'hôtel plutôt que dans la liste du client,
// qui n'est qu'un raccourci.
bool Hotel::supprimerClient(Client* c)
{
    if (!c || !clients.contains(c))
        return false;
    for (const Reservation* r : reservations) {
        if (r->getClient() == c) {
            Q_EMIT message(tr("« %1 » a des réservations : suppression refusée.").arg(c->nomComplet()));
            return false;
        }
    }
    clients.removeOne(c);
    delete c;
    return true;
}

/**
 * Valide puis ajoute une réservation :
 *  - l'espace et le client doivent appartenir à l'hôtel ;
 *  - la réservation doit porter sur cet espace ;
 *  - dates cohérentes, 1 <= nbPersonnes <= capacite(), pas de chevauchement.
 *
 * NB : le « séjour minimum » des suites (note du diagramme) n'est pas vérifié
 * ici : aucune durée n'est définie. À ajouter dans cette méthode et dans
 * modifierReservation() le jour où la valeur est fixée.
 */
bool Hotel::modifierClient(Client* c, const QString &nom, const QString &prenom,
                           const QString &email, const QString &telephone)
{
    if (!c || !clients.contains(c))
        return false;
    if (nom.trimmed().isEmpty()) {
        Q_EMIT message(tr("Le nom du client ne peut pas être vide."));
        return false;
    }
    c->setNom(nom.trimmed());
    c->setPrenom(prenom.trimmed());
    c->setEmail(email.trimmed());
    c->setTelephone(telephone.trimmed());
    for (Reservation* r : c->getReservations())
        notifier(this, r);   // le nom du client est affiché dans l'arbre
    return true;
}

bool Hotel::ajouterReservation(Espace* e, Reservation* r)
{
    if (!e || !r || !espaces.contains(e) || r->getEspace() != e) {
        Q_EMIT message(tr("Réservation invalide : espace inconnu."));
        return false;
    }
    if (reservations.contains(r))
        return false;
    if (!r->getClient() || !clients.contains(r->getClient())) {
        Q_EMIT message(tr("Réservation invalide : client inconnu."));
        return false;
    }

    const QString erreur = erreurCreneau(e, r->getArrivee(), r->getDepart(), r->getNbPersonnes(), nullptr);
    if (!erreur.isEmpty()) {
        Q_EMIT message(erreur);
        return false;
    }

    const int ligne = e->nbEnfants();
    beginInsertRows(indexDe(this, e), ligne, ligne);
    e->ajouterReservation(r);
    reservations.append(r);
    endInsertRows();

    r->getClient()->ajouterReservation(r);
    notifier(this, e);
    return true;
}

// Modifie les dates et le nombre de personnes, en revérifiant les règles
// (en ignorant la réservation elle-même pour le test de chevauchement).
bool Hotel::modifierReservation(Reservation* r, const QDate &arrivee, const QDate &depart, int nbPersonnes)
{
    if (!r || !reservations.contains(r))
        return false;

    const QString erreur = erreurCreneau(r->getEspace(), arrivee, depart, nbPersonnes, r);
    if (!erreur.isEmpty()) {
        Q_EMIT message(erreur);
        return false;
    }

    r->setArrivee(arrivee);
    r->setDepart(depart);
    r->setNbPersonnes(nbPersonnes);
    notifierArbre(this, r);   // montant de la réservation et de ses options
    return true;
}

bool Hotel::ajouterOption(Reservation* r, Option* o)
{
    if (!r || !o || !reservations.contains(r))
        return false;

    const Espace* e = r->getEspace();
    if (!e || !e->accepteOptions()) {
        Q_EMIT message(tr("« %1 » n'accepte pas d'options.").arg(e ? e->getNom() : QString()));
        return false;
    }
    if (o->parent()) {   // « une option appartient à au plus une réservation »
        Q_EMIT message(tr("Cette option est déjà rattachée à une réservation."));
        return false;
    }

    // Toutes les conditions sont vérifiées : Reservation::ajouterOption ne peut
    // plus échouer, on peut donc annoncer l'insertion aux vues.
    const int ligne = r->nbEnfants();
    beginInsertRows(indexDe(this, r), ligne, ligne);
    const bool ok = r->ajouterOption(o);
    endInsertRows();

    notifier(this, r);   // le montant total change
    return ok;
}

// ===========================================================================
// Suppressions
// ===========================================================================

/**
 * Supprime l'élément désigné par l'index (et détruit l'objet) :
 *  - Option      : retirée de sa réservation ;
 *  - Reservation : retirée de l'espace, de l'hôtel et du client ; ses options sont détruites ;
 *  - Espace      : refusé s'il a encore des réservations (pour ne pas perdre
 *                  de données sans le vouloir : supprimez-les d'abord).
 */
bool Hotel::supprimerElement(const QModelIndex &index)
{
    if (!index.isValid())
        return false;

    Noeud* n = static_cast<Noeud*>(index.internalPointer());

    if (auto* o = dynamic_cast<Option*>(n)) {
        auto* r = dynamic_cast<Reservation*>(o->parent());
        if (!r)
            return false;
        const int ligne = ligneDe(o, espaces);
        beginRemoveRows(indexDe(this, r), ligne, ligne);
        r->supprimerOption(o);
        endRemoveRows();
        delete o;
        notifier(this, r);   // le montant total change
        return true;
    }

    if (auto* r = dynamic_cast<Reservation*>(n)) {
        Espace* e = r->getEspace();
        const int ligne = ligneDe(r, espaces);
        beginRemoveRows(indexDe(this, e), ligne, ligne);
        e->supprimerReservation(r);
        reservations.removeOne(r);
        endRemoveRows();
        if (Client* c = r->getClient())
            c->supprimerReservation(r);
        delete r;            // détruit aussi ses options
        return true;
    }

    if (auto* e = dynamic_cast<Espace*>(n)) {
        if (e->nbEnfants() > 0) {
            Q_EMIT message(tr("« %1 » a des réservations : supprimez-les d'abord.").arg(e->getNom()));
            return false;
        }
        const int ligne = espaces.indexOf(e);
        beginRemoveRows(QModelIndex(), ligne, ligne);
        espaces.removeAt(ligne);
        endRemoveRows();
        delete e;
        return true;
    }

    return false;
}

/**
 * Sélection multiple. Les index sont d'abord convertis en pointeurs, puis
 * supprimés dans l'ordre options -> réservations -> espaces : sinon la
 * suppression d'une réservation détruirait des options encore sélectionnées,
 * et les numéros de ligne changeraient en cours de route.
 * Renvoie true seulement si tout a été supprimé.
 */
bool Hotel::supprimerElements(const QModelIndexList &indexes)
{
    QList<Option*> optionsASupprimer;
    QList<Reservation*> reservationsASupprimer;
    QList<Espace*> espacesASupprimer;

    for (const QModelIndex &idx : indexes) {
        if (!idx.isValid())
            continue;
        Noeud* n = static_cast<Noeud*>(idx.internalPointer());
        // Une même ligne arrive une fois par colonne sélectionnée : on ignore les doublons.
        if (auto* o = dynamic_cast<Option*>(n)) {
            if (!optionsASupprimer.contains(o)) optionsASupprimer.append(o);
        } else if (auto* r = dynamic_cast<Reservation*>(n)) {
            if (!reservationsASupprimer.contains(r)) reservationsASupprimer.append(r);
        } else if (auto* e = dynamic_cast<Espace*>(n)) {
            if (!espacesASupprimer.contains(e)) espacesASupprimer.append(e);
        }
    }

    bool toutSupprime = true;
    for (Option* o : optionsASupprimer)
        toutSupprime &= supprimerElement(indexDe(this, o));
    for (Reservation* r : reservationsASupprimer)
        toutSupprime &= supprimerElement(indexDe(this, r));
    for (Espace* e : espacesASupprimer)
        toutSupprime &= supprimerElement(indexDe(this, e));
    return toutSupprime;
}

// ===========================================================================
// Getters / Setters
// ===========================================================================

QString Hotel::getNom() const
{
    return nom;
}

void Hotel::setNom(const QString &nouveauNom)
{
    nom = nouveauNom;
}

const QList<Espace*> &Hotel::getEspaces() const
{
    return espaces;
}

const QList<Client*> &Hotel::getClients() const
{
    return clients;
}

const QList<Reservation*> &Hotel::getReservations() const
{
    return reservations;
}
