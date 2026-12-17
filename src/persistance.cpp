#include "persistance.h"

#include "hotel.h"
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

#include <QDate>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>
#include <cmath>

// ===========================================================================
// 1. Structure intermédiaire NEUTRE (ni JSON, ni XML, ni classes du modèle)
//
// Les deux formats de fichier sont convertis vers/depuis cette structure, et la
// structure est convertie vers/depuis le modèle. Ainsi les règles de lecture
// des classes (Suite, Navette...) ne sont écrites qu'une seule fois.
// ===========================================================================
namespace {

const char *const FORMAT = "laoa23-hotel";   // valeur du champ « format »
const int VERSION = 1;                         // version du format

struct OptionD {
    QString type;            // petitDejeuner | parking | piscinePrivee | navette
    double prix = 0;
    int nbTrajets = 0;       // seulement pour la navette
};

struct ReservationD {
    QString client;          // identifiant du client
    QDate arrivee;
    QDate depart;
    int nbPersonnes = 1;
    QList<OptionD> options;
};

struct EspaceD {
    QString type;            // chambre | suite | piece
    QString nom;
    double prix = 0;
    // chambre
    bool bureau = false;
    bool litDouble = false;
    // suite
    int capaciteMax = 0;
    int nbPieces = 0;
    int nbChambres = 0;
    double supplementService = 0;
    // pièce privatisable
    QString typePiece;       // piscine | salleDeFetes | salleDeReunion
    int capaciteAccueil = 0;
    // suite ET pièce privatisable
    QStringList atouts;      // piscineIntegree | piano | balcon | terrasse | salon
    QList<ReservationD> reservations;
};

struct ClientD {
    QString id, nom, prenom, email, telephone;
};

struct HotelD {
    QString nom;
    QList<ClientD> clients;
    QList<EspaceD> espaces;
};

// Libellé d'un espace dans les messages d'erreur : « Espace n°2 « Suite royale » »
// (sans les guillemets si le nom est vide ou absent).
QString ctxEspace(int index, const QString &nom)
{
    if (nom.trimmed().isEmpty())
        return Persistance::tr("Espace n°%1").arg(index + 1);
    return Persistance::tr("Espace n°%1 « %2 »").arg(index + 1).arg(nom);
}

// ===========================================================================
// 2. Textes des énumérations
// ===========================================================================

struct SpecTexte { Specificite valeur; const char *texte; };
const SpecTexte SPECIFICITES[] = {
    {Specificite::PiscineIntegree, "piscineIntegree"},
    {Specificite::Piano,           "piano"},
    {Specificite::Balcon,          "balcon"},
    {Specificite::Terrasse,        "terrasse"},
    {Specificite::Salon,           "salon"},
};

struct PieceTexte { TypePiece valeur; const char *texte; };
const PieceTexte TYPES_PIECE[] = {
    {TypePiece::Piscine,        "piscine"},
    {TypePiece::SalleDeFetes,   "salleDeFetes"},
    {TypePiece::SalleDeReunion, "salleDeReunion"},
};

QString texteDe(Specificite s)
{
    for (const SpecTexte &t : SPECIFICITES)
        if (t.valeur == s)
            return QString::fromLatin1(t.texte);
    return QString();
}

bool specificiteDe(const QString &texte, Specificite &sortie)
{
    for (const SpecTexte &t : SPECIFICITES)
        if (texte == QLatin1String(t.texte)) {
            sortie = t.valeur;
            return true;
        }
    return false;
}

QString texteDe(TypePiece p)
{
    for (const PieceTexte &t : TYPES_PIECE)
        if (t.valeur == p)
            return QString::fromLatin1(t.texte);
    return QString();
}

bool typePieceDe(const QString &texte, TypePiece &sortie)
{
    for (const PieceTexte &t : TYPES_PIECE)
        if (texte == QLatin1String(t.texte)) {
            sortie = t.valeur;
            return true;
        }
    return false;
}

// ===========================================================================
// 3. MODÈLE -> structure intermédiaire
// ===========================================================================

bool extraire(const Hotel &hotel, HotelD &d, QString &erreur)
{
    d.nom = hotel.getNom();

    for (const Client *c : hotel.getClients())
        d.clients.append({c->getIdClient(), c->getNom(), c->getPrenom(), c->getEmail(), c->getTelephone()});

    for (const Espace *e : hotel.getEspaces()) {
        EspaceD ed;
        ed.nom = e->getNom();
        ed.prix = e->getPrix();

        if (const auto *ch = dynamic_cast<const ChambreSimple *>(e)) {
            ed.type = QStringLiteral("chambre");
            ed.bureau = ch->hasBureau();
            ed.litDouble = ch->hasLitDouble();
        } else if (const auto *su = dynamic_cast<const Suite *>(e)) {
            ed.type = QStringLiteral("suite");
            ed.capaciteMax = su->getCapaciteMax();
            ed.nbPieces = su->getNbPieces();
            ed.nbChambres = su->getNbChambres();
            ed.supplementService = su->getSupplementService();
            for (Specificite s : su->getAtouts())
                ed.atouts << texteDe(s);
        } else if (const auto *pp = dynamic_cast<const PiecePrivatisable *>(e)) {
            ed.type = QStringLiteral("piece");
            ed.typePiece = texteDe(pp->getType());
            ed.capaciteAccueil = pp->getCapaciteAccueil();
            for (Specificite s : pp->getAtouts())
                ed.atouts << texteDe(s);
        } else {
            erreur = Persistance::tr("Type d'espace non exportable : « %1 ».").arg(e->getNom());
            return false;
        }

        for (const Reservation *r : e->getReservations()) {
            ReservationD rd;
            rd.client = r->getClient()->getIdClient();
            rd.arrivee = r->getArrivee();
            rd.depart = r->getDepart();
            rd.nbPersonnes = r->getNbPersonnes();
            for (const Option *o : r->getOptions()) {
                OptionD od;
                od.prix = o->getPrix();
                if (dynamic_cast<const PetitDejeuner *>(o)) {
                    od.type = QStringLiteral("petitDejeuner");
                } else if (dynamic_cast<const Parking *>(o)) {
                    od.type = QStringLiteral("parking");
                } else if (dynamic_cast<const PiscinePrivee *>(o)) {
                    od.type = QStringLiteral("piscinePrivee");
                } else if (const auto *na = dynamic_cast<const Navette *>(o)) {
                    od.type = QStringLiteral("navette");
                    od.nbTrajets = na->getNbTrajets();
                } else {
                    erreur = Persistance::tr("Type d'option non exportable (espace « %1 »).").arg(e->getNom());
                    return false;
                }
                rd.options.append(od);
            }
            ed.reservations.append(rd);
        }
        d.espaces.append(ed);
    }
    return true;
}

// ===========================================================================
// 4. Structure intermédiaire -> MODÈLE (avec toutes les règles métier)
// ===========================================================================

bool construire(const HotelD &d, Hotel &cible, QString &erreur)
{
    // Hôtel temporaire : on n'y touche l'hôtel réel qu'à la toute fin.
    Hotel tmp(d.nom);
    QString dernierMessage;
    QObject::connect(&tmp, &Hotel::message, &tmp, [&](const QString &m) { dernierMessage = m; });

    // --- Clients -----------------------------------------------------------
    for (int i = 0; i < d.clients.size(); ++i) {
        const ClientD &cd = d.clients.at(i);
        auto *c = new Client(cd.id.trimmed(), cd.nom, cd.prenom, cd.email, cd.telephone);
        dernierMessage.clear();
        if (!tmp.ajouterClient(c)) {
            delete c;   // refusé : Hotel n'en est pas propriétaire
            erreur = Persistance::tr("Client n°%1 : %2").arg(i + 1).arg(dernierMessage);
            return false;
        }
    }
    QHash<QString, Client *> parId;
    for (Client *c : tmp.getClients())
        parId.insert(c->getIdClient(), c);

    // --- Espaces, réservations, options ------------------------------------
    for (int i = 0; i < d.espaces.size(); ++i) {
        const EspaceD &ed = d.espaces.at(i);
        const QString ctxE = ctxEspace(i, ed.nom);

        if (!std::isfinite(ed.prix) || ed.prix < 0) {
            erreur = Persistance::tr("%1 : le prix doit être un nombre positif ou nul.").arg(ctxE);
            return false;
        }

        QList<Specificite> atouts;
        for (const QString &t : ed.atouts) {
            Specificite s;
            if (!specificiteDe(t, s)) {
                erreur = Persistance::tr("%1 : atout inconnu « %2 ».").arg(ctxE, t);
                return false;
            }
            atouts.append(s);
        }

        Espace *e = nullptr;
        if (ed.type == QLatin1String("chambre")) {
            e = new ChambreSimple(ed.nom, ed.prix, ed.bureau, ed.litDouble);
        } else if (ed.type == QLatin1String("suite")) {
            if (ed.capaciteMax < 1 || ed.nbPieces < 1 || ed.nbChambres < 0 || ed.nbChambres > ed.nbPieces
                || !std::isfinite(ed.supplementService) || ed.supplementService < 0) {
                erreur = Persistance::tr("%1 : valeurs de suite invalides (capacité ≥ 1, pièces ≥ 1, "
                                         "0 ≤ chambres ≤ pièces, supplément ≥ 0).").arg(ctxE);
                return false;
            }
            e = new Suite(ed.nom, ed.prix, ed.capaciteMax, ed.nbPieces, ed.nbChambres, atouts, ed.supplementService);
        } else if (ed.type == QLatin1String("piece")) {
            TypePiece tp;
            if (!typePieceDe(ed.typePiece, tp)) {
                erreur = Persistance::tr("%1 : type de pièce inconnu « %2 ».").arg(ctxE, ed.typePiece);
                return false;
            }
            if (ed.capaciteAccueil < 1) {
                erreur = Persistance::tr("%1 : la capacité d'accueil doit être au moins 1.").arg(ctxE);
                return false;
            }
            e = new PiecePrivatisable(ed.nom, ed.prix, tp, ed.capaciteAccueil, atouts);
        } else {
            erreur = Persistance::tr("%1 : type d'espace inconnu « %2 » (chambre, suite ou piece attendu).")
                         .arg(ctxE, ed.type);
            return false;
        }

        dernierMessage.clear();
        if (!tmp.ajouterEspace(e)) {
            delete e;
            erreur = Persistance::tr("%1 : %2").arg(ctxE, dernierMessage);
            return false;
        }

        for (int j = 0; j < ed.reservations.size(); ++j) {
            const ReservationD &rd = ed.reservations.at(j);
            const QString ctxR = Persistance::tr("%1, réservation n°%2").arg(ctxE).arg(j + 1);

            Client *client = parId.value(rd.client, nullptr);
            if (!client) {
                erreur = Persistance::tr("%1 : le client « %2 » n'existe pas dans la liste des clients.")
                             .arg(ctxR, rd.client);
                return false;
            }

            auto *r = new Reservation(e, client, rd.arrivee, rd.depart, rd.nbPersonnes);
            dernierMessage.clear();
            if (!tmp.ajouterReservation(e, r)) {
                delete r;
                erreur = Persistance::tr("%1 : %2").arg(ctxR, dernierMessage);
                return false;
            }

            for (int k = 0; k < rd.options.size(); ++k) {
                const OptionD &od = rd.options.at(k);
                const QString ctxO = Persistance::tr("%1, option n°%2").arg(ctxR).arg(k + 1);

                if (!std::isfinite(od.prix) || od.prix < 0) {
                    erreur = Persistance::tr("%1 : le prix doit être un nombre positif ou nul.").arg(ctxO);
                    return false;
                }
                Option *o = nullptr;
                if (od.type == QLatin1String("petitDejeuner"))
                    o = new PetitDejeuner(od.prix);
                else if (od.type == QLatin1String("parking"))
                    o = new Parking(od.prix);
                else if (od.type == QLatin1String("piscinePrivee"))
                    o = new PiscinePrivee(od.prix);
                else if (od.type == QLatin1String("navette")) {
                    if (od.nbTrajets < 1) {
                        erreur = Persistance::tr("%1 : une navette demande au moins 1 trajet.").arg(ctxO);
                        return false;
                    }
                    o = new Navette(od.prix, od.nbTrajets);
                } else {
                    erreur = Persistance::tr("%1 : type d'option inconnu « %2 ».").arg(ctxO, od.type);
                    return false;
                }

                dernierMessage.clear();
                if (!tmp.ajouterOption(r, o)) {
                    delete o;
                    erreur = Persistance::tr("%1 : %2").arg(ctxO, dernierMessage);
                    return false;
                }
            }
        }
    }

    // Tout est valide : on remplace l'hôtel réel en une seule opération.
    cible.remplacerContenuPar(tmp);
    return true;
}

// ===========================================================================
// 5. JSON : lecture
// ===========================================================================

// Chaque fonction lit UN champ, vérifie son type et, en cas de problème, remplit
// « erreur » avec un message qui nomme l'élément fautif (ctx) et le champ.

QString msgManque(const QString &ctx, const char *cle)
{
    return Persistance::tr("%1 : le champ « %2 » est obligatoire.").arg(ctx, QString::fromLatin1(cle));
}
QString msgType(const QString &ctx, const char *cle, const QString &attendu)
{
    return Persistance::tr("%1 : le champ « %2 » doit être %3.").arg(ctx, QString::fromLatin1(cle), attendu);
}

bool jTexte(const QJsonObject &o, const char *cle, bool obligatoire, QString &out, const QString &ctx, QString &erreur)
{
    const QJsonValue v = o.value(QLatin1String(cle));
    if (v.isUndefined() || v.isNull()) {
        if (obligatoire) { erreur = msgManque(ctx, cle); return false; }
        return true;
    }
    if (!v.isString()) { erreur = msgType(ctx, cle, Persistance::tr("un texte")); return false; }
    out = v.toString();
    return true;
}

bool jNombre(const QJsonObject &o, const char *cle, bool obligatoire, double &out, const QString &ctx, QString &erreur)
{
    const QJsonValue v = o.value(QLatin1String(cle));
    if (v.isUndefined() || v.isNull()) {
        if (obligatoire) { erreur = msgManque(ctx, cle); return false; }
        return true;
    }
    if (!v.isDouble()) { erreur = msgType(ctx, cle, Persistance::tr("un nombre")); return false; }
    out = v.toDouble();
    return true;
}

bool jEntier(const QJsonObject &o, const char *cle, bool obligatoire, int &out, const QString &ctx, QString &erreur)
{
    const QJsonValue v = o.value(QLatin1String(cle));
    if (v.isUndefined() || v.isNull()) {
        if (obligatoire) { erreur = msgManque(ctx, cle); return false; }
        return true;
    }
    if (!v.isDouble() || v.toDouble() != std::floor(v.toDouble()) || std::fabs(v.toDouble()) > 1e9) {
        erreur = msgType(ctx, cle, Persistance::tr("un nombre entier"));
        return false;
    }
    out = int(v.toDouble());
    return true;
}

bool jBool(const QJsonObject &o, const char *cle, bool &out, const QString &ctx, QString &erreur)
{
    const QJsonValue v = o.value(QLatin1String(cle));
    if (v.isUndefined() || v.isNull())
        return true;   // facultatif
    if (!v.isBool()) { erreur = msgType(ctx, cle, Persistance::tr("true ou false")); return false; }
    out = v.toBool();
    return true;
}

bool jDate(const QJsonObject &o, const char *cle, QDate &out, const QString &ctx, QString &erreur)
{
    QString t;
    if (!jTexte(o, cle, true, t, ctx, erreur))
        return false;
    out = QDate::fromString(t, QStringLiteral("yyyy-MM-dd"));
    if (!out.isValid()) {
        erreur = msgType(ctx, cle, Persistance::tr("une date au format AAAA-MM-JJ (reçu « %1 »)").arg(t));
        return false;
    }
    return true;
}

// Tableau facultatif (absent = vide). Chaque élément doit être de type « objet ».
bool jTableauObjets(const QJsonObject &o, const char *cle, QList<QJsonObject> &out, const QString &ctx, QString &erreur)
{
    const QJsonValue v = o.value(QLatin1String(cle));
    if (v.isUndefined() || v.isNull())
        return true;
    if (!v.isArray()) { erreur = msgType(ctx, cle, Persistance::tr("une liste")); return false; }
    for (const QJsonValue &e : v.toArray()) {
        if (!e.isObject()) { erreur = msgType(ctx, cle, Persistance::tr("une liste d'objets")); return false; }
        out.append(e.toObject());
    }
    return true;
}

bool jListeTextes(const QJsonObject &o, const char *cle, QStringList &out, const QString &ctx, QString &erreur)
{
    const QJsonValue v = o.value(QLatin1String(cle));
    if (v.isUndefined() || v.isNull())
        return true;
    if (!v.isArray()) { erreur = msgType(ctx, cle, Persistance::tr("une liste de textes")); return false; }
    for (const QJsonValue &e : v.toArray()) {
        if (!e.isString()) { erreur = msgType(ctx, cle, Persistance::tr("une liste de textes")); return false; }
        out << e.toString();
    }
    return true;
}

bool lireJson(const QByteArray &octets, HotelD &d, QString &erreur)
{
    QJsonParseError pe;
    const QJsonDocument doc = QJsonDocument::fromJson(octets, &pe);
    if (pe.error != QJsonParseError::NoError) {
        erreur = Persistance::tr("JSON invalide (caractère %1) : %2").arg(pe.offset).arg(pe.errorString());
        return false;
    }
    if (!doc.isObject()) {
        erreur = Persistance::tr("JSON invalide : un objet { ... } est attendu à la racine.");
        return false;
    }
    const QJsonObject racine = doc.object();
    const QString ctx = Persistance::tr("Fichier");

    QString format = QString::fromLatin1(FORMAT);
    if (!jTexte(racine, "format", false, format, ctx, erreur))
        return false;
    if (format != QLatin1String(FORMAT)) {
        erreur = Persistance::tr("Ce fichier n'est pas un hôtel LAOA23 (format « %1 »).").arg(format);
        return false;
    }
    int version = VERSION;
    if (!jEntier(racine, "version", false, version, ctx, erreur))
        return false;
    if (version != VERSION) {
        erreur = Persistance::tr("Version de format %1 non prise en charge (attendu : %2).").arg(version).arg(VERSION);
        return false;
    }
    if (!jTexte(racine, "nom", false, d.nom, ctx, erreur))
        return false;

    QList<QJsonObject> clients, espaces;
    if (!jTableauObjets(racine, "clients", clients, ctx, erreur)
        || !jTableauObjets(racine, "espaces", espaces, ctx, erreur))
        return false;

    for (int i = 0; i < clients.size(); ++i) {
        const QString c = Persistance::tr("Client n°%1").arg(i + 1);
        ClientD cd;
        if (!jTexte(clients[i], "id", true, cd.id, c, erreur)
            || !jTexte(clients[i], "nom", true, cd.nom, c, erreur)
            || !jTexte(clients[i], "prenom", false, cd.prenom, c, erreur)
            || !jTexte(clients[i], "email", false, cd.email, c, erreur)
            || !jTexte(clients[i], "telephone", false, cd.telephone, c, erreur))
            return false;
        d.clients.append(cd);
    }

    for (int i = 0; i < espaces.size(); ++i) {
        const QJsonObject &eo = espaces.at(i);
        QString nomPourContexte = eo.value(QLatin1String("nom")).toString();
        const QString ce = ctxEspace(i, nomPourContexte);
        EspaceD ed;
        if (!jTexte(eo, "type", true, ed.type, ce, erreur)
            || !jTexte(eo, "nom", true, ed.nom, ce, erreur)
            || !jNombre(eo, "prix", true, ed.prix, ce, erreur)
            || !jBool(eo, "bureau", ed.bureau, ce, erreur)
            || !jBool(eo, "litDouble", ed.litDouble, ce, erreur)
            || !jEntier(eo, "capaciteMax", ed.type == QLatin1String("suite"), ed.capaciteMax, ce, erreur)
            || !jEntier(eo, "nbPieces", ed.type == QLatin1String("suite"), ed.nbPieces, ce, erreur)
            || !jEntier(eo, "nbChambres", ed.type == QLatin1String("suite"), ed.nbChambres, ce, erreur)
            || !jNombre(eo, "supplementService", false, ed.supplementService, ce, erreur)
            || !jTexte(eo, "typePiece", ed.type == QLatin1String("piece"), ed.typePiece, ce, erreur)
            || !jEntier(eo, "capaciteAccueil", ed.type == QLatin1String("piece"), ed.capaciteAccueil, ce, erreur)
            || !jListeTextes(eo, "atouts", ed.atouts, ce, erreur))
            return false;

        QList<QJsonObject> reservations;
        if (!jTableauObjets(eo, "reservations", reservations, ce, erreur))
            return false;
        for (int j = 0; j < reservations.size(); ++j) {
            const QString cr = Persistance::tr("%1, réservation n°%2").arg(ce).arg(j + 1);
            ReservationD rd;
            if (!jTexte(reservations[j], "client", true, rd.client, cr, erreur)
                || !jDate(reservations[j], "arrivee", rd.arrivee, cr, erreur)
                || !jDate(reservations[j], "depart", rd.depart, cr, erreur)
                || !jEntier(reservations[j], "nbPersonnes", true, rd.nbPersonnes, cr, erreur))
                return false;

            QList<QJsonObject> options;
            if (!jTableauObjets(reservations[j], "options", options, cr, erreur))
                return false;
            for (int k = 0; k < options.size(); ++k) {
                const QString co = Persistance::tr("%1, option n°%2").arg(cr).arg(k + 1);
                OptionD od;
                if (!jTexte(options[k], "type", true, od.type, co, erreur)
                    || !jNombre(options[k], "prix", true, od.prix, co, erreur)
                    || !jEntier(options[k], "nbTrajets", od.type == QLatin1String("navette"), od.nbTrajets, co, erreur))
                    return false;
                rd.options.append(od);
            }
            ed.reservations.append(rd);
        }
        d.espaces.append(ed);
    }
    return true;
}

// ===========================================================================
// 6. JSON : écriture
// ===========================================================================

QByteArray ecrireJson(const HotelD &d)
{
    QJsonObject racine;
    racine.insert(QStringLiteral("format"), QString::fromLatin1(FORMAT));
    racine.insert(QStringLiteral("version"), VERSION);
    racine.insert(QStringLiteral("nom"), d.nom);

    QJsonArray clients;
    for (const ClientD &c : d.clients) {
        QJsonObject o;
        o.insert(QStringLiteral("id"), c.id);
        o.insert(QStringLiteral("nom"), c.nom);
        o.insert(QStringLiteral("prenom"), c.prenom);
        o.insert(QStringLiteral("email"), c.email);
        o.insert(QStringLiteral("telephone"), c.telephone);
        clients.append(o);
    }
    racine.insert(QStringLiteral("clients"), clients);

    QJsonArray espaces;
    for (const EspaceD &e : d.espaces) {
        QJsonObject o;
        o.insert(QStringLiteral("type"), e.type);
        o.insert(QStringLiteral("nom"), e.nom);
        o.insert(QStringLiteral("prix"), e.prix);
        if (e.type == QLatin1String("chambre")) {
            o.insert(QStringLiteral("bureau"), e.bureau);
            o.insert(QStringLiteral("litDouble"), e.litDouble);
        } else if (e.type == QLatin1String("suite")) {
            o.insert(QStringLiteral("capaciteMax"), e.capaciteMax);
            o.insert(QStringLiteral("nbPieces"), e.nbPieces);
            o.insert(QStringLiteral("nbChambres"), e.nbChambres);
            o.insert(QStringLiteral("atouts"), QJsonArray::fromStringList(e.atouts));
            o.insert(QStringLiteral("supplementService"), e.supplementService);
        } else {
            o.insert(QStringLiteral("typePiece"), e.typePiece);
            o.insert(QStringLiteral("capaciteAccueil"), e.capaciteAccueil);
            o.insert(QStringLiteral("atouts"), QJsonArray::fromStringList(e.atouts));
        }

        QJsonArray reservations;
        for (const ReservationD &r : e.reservations) {
            QJsonObject ro;
            ro.insert(QStringLiteral("client"), r.client);
            ro.insert(QStringLiteral("arrivee"), r.arrivee.toString(QStringLiteral("yyyy-MM-dd")));
            ro.insert(QStringLiteral("depart"), r.depart.toString(QStringLiteral("yyyy-MM-dd")));
            ro.insert(QStringLiteral("nbPersonnes"), r.nbPersonnes);
            QJsonArray options;
            for (const OptionD &op : r.options) {
                QJsonObject oo;
                oo.insert(QStringLiteral("type"), op.type);
                oo.insert(QStringLiteral("prix"), op.prix);
                if (op.type == QLatin1String("navette"))
                    oo.insert(QStringLiteral("nbTrajets"), op.nbTrajets);
                options.append(oo);
            }
            ro.insert(QStringLiteral("options"), options);
            reservations.append(ro);
        }
        o.insert(QStringLiteral("reservations"), reservations);
        espaces.append(o);
    }
    racine.insert(QStringLiteral("espaces"), espaces);

    return QJsonDocument(racine).toJson(QJsonDocument::Indented);
}

// ===========================================================================
// 7. XML : lecture (QXmlStreamReader)
// ===========================================================================

QString xmlCtx(const QString &ctx, const QXmlStreamReader &x)
{
    return Persistance::tr("%1 (ligne %2)").arg(ctx).arg(x.lineNumber());
}

bool xTexte(const QXmlStreamAttributes &a, const char *cle, bool obligatoire, QString &out,
            const QString &ctx, QString &erreur)
{
    if (!a.hasAttribute(QLatin1String(cle))) {
        if (obligatoire) { erreur = Persistance::tr("%1 : l'attribut « %2 » est obligatoire.").arg(ctx, QString::fromLatin1(cle)); return false; }
        return true;
    }
    out = a.value(QLatin1String(cle)).toString();
    return true;
}

bool xNombre(const QXmlStreamAttributes &a, const char *cle, bool obligatoire, double &out,
             const QString &ctx, QString &erreur)
{
    QString t;
    if (!xTexte(a, cle, obligatoire, t, ctx, erreur))
        return false;
    if (t.isEmpty() && !obligatoire)
        return true;
    bool ok = false;
    const double v = t.toDouble(&ok);   // toujours avec le point décimal
    if (!ok) { erreur = Persistance::tr("%1 : l'attribut « %2 » doit être un nombre (reçu « %3 »).").arg(ctx, QString::fromLatin1(cle), t); return false; }
    out = v;
    return true;
}

bool xEntier(const QXmlStreamAttributes &a, const char *cle, bool obligatoire, int &out,
             const QString &ctx, QString &erreur)
{
    QString t;
    if (!xTexte(a, cle, obligatoire, t, ctx, erreur))
        return false;
    if (t.isEmpty() && !obligatoire)
        return true;
    bool ok = false;
    const int v = t.toInt(&ok);
    if (!ok) { erreur = Persistance::tr("%1 : l'attribut « %2 » doit être un nombre entier (reçu « %3 »).").arg(ctx, QString::fromLatin1(cle), t); return false; }
    out = v;
    return true;
}

bool xBool(const QXmlStreamAttributes &a, const char *cle, bool &out, const QString &ctx, QString &erreur)
{
    QString t;
    if (!xTexte(a, cle, false, t, ctx, erreur))
        return false;
    if (t.isEmpty())
        return true;
    if (t == QLatin1String("true") || t == QLatin1String("1")) { out = true; return true; }
    if (t == QLatin1String("false") || t == QLatin1String("0")) { out = false; return true; }
    erreur = Persistance::tr("%1 : l'attribut « %2 » doit valoir true ou false (reçu « %3 »).").arg(ctx, QString::fromLatin1(cle), t);
    return false;
}

bool xDate(const QXmlStreamAttributes &a, const char *cle, QDate &out, const QString &ctx, QString &erreur)
{
    QString t;
    if (!xTexte(a, cle, true, t, ctx, erreur))
        return false;
    out = QDate::fromString(t, QStringLiteral("yyyy-MM-dd"));
    if (!out.isValid()) {
        erreur = Persistance::tr("%1 : l'attribut « %2 » doit être une date AAAA-MM-JJ (reçu « %3 »).").arg(ctx, QString::fromLatin1(cle), t);
        return false;
    }
    return true;
}

bool inattendu(const QXmlStreamReader &x, const QString &ctx, QString &erreur)
{
    erreur = Persistance::tr("%1 : élément inattendu <%2>.").arg(xmlCtx(ctx, x), x.name().toString());
    return false;
}

bool lireXml(const QByteArray &octets, HotelD &d, QString &erreur)
{
    QXmlStreamReader x(octets);
    const QString ctxFichier = Persistance::tr("Fichier");

    if (!x.readNextStartElement()) {
        erreur = Persistance::tr("XML invalide (ligne %1) : %2").arg(x.lineNumber()).arg(x.errorString());
        return false;
    }
    if (x.name() != QLatin1String("hotel")) {
        erreur = Persistance::tr("Ce fichier n'est pas un hôtel LAOA23 (élément racine <%1>, <hotel> attendu).").arg(x.name().toString());
        return false;
    }

    {
        const QXmlStreamAttributes a = x.attributes();
        QString format = QString::fromLatin1(FORMAT);
        int version = VERSION;
        if (!xTexte(a, "format", false, format, ctxFichier, erreur)
            || !xEntier(a, "version", false, version, ctxFichier, erreur)
            || !xTexte(a, "nom", false, d.nom, ctxFichier, erreur))
            return false;
        if (format != QLatin1String(FORMAT)) {
            erreur = Persistance::tr("Ce fichier n'est pas un hôtel LAOA23 (format « %1 »).").arg(format);
            return false;
        }
        if (version != VERSION) {
            erreur = Persistance::tr("Version de format %1 non prise en charge (attendu : %2).").arg(version).arg(VERSION);
            return false;
        }
    }

    while (x.readNextStartElement()) {
        // ---------------------------------------------------------------- <clients>
        if (x.name() == QLatin1String("clients")) {
            while (x.readNextStartElement()) {
                if (x.name() != QLatin1String("client"))
                    return inattendu(x, ctxFichier, erreur);
                const QString c = xmlCtx(Persistance::tr("Client n°%1").arg(d.clients.size() + 1), x);
                const QXmlStreamAttributes a = x.attributes();
                ClientD cd;
                if (!xTexte(a, "id", true, cd.id, c, erreur) || !xTexte(a, "nom", true, cd.nom, c, erreur)
                    || !xTexte(a, "prenom", false, cd.prenom, c, erreur)
                    || !xTexte(a, "email", false, cd.email, c, erreur)
                    || !xTexte(a, "telephone", false, cd.telephone, c, erreur))
                    return false;
                d.clients.append(cd);
                x.skipCurrentElement();
            }
        // ---------------------------------------------------------------- <espaces>
        } else if (x.name() == QLatin1String("espaces")) {
            while (x.readNextStartElement()) {
                if (x.name() != QLatin1String("espace"))
                    return inattendu(x, ctxFichier, erreur);
                const QXmlStreamAttributes a = x.attributes();
                const QString ce = xmlCtx(ctxEspace(d.espaces.size(), a.value(QLatin1String("nom")).toString()), x);
                EspaceD ed;
                const bool suite = a.value(QLatin1String("type")) == QLatin1String("suite");
                const bool piece = a.value(QLatin1String("type")) == QLatin1String("piece");
                if (!xTexte(a, "type", true, ed.type, ce, erreur) || !xTexte(a, "nom", true, ed.nom, ce, erreur)
                    || !xNombre(a, "prix", true, ed.prix, ce, erreur)
                    || !xBool(a, "bureau", ed.bureau, ce, erreur) || !xBool(a, "litDouble", ed.litDouble, ce, erreur)
                    || !xEntier(a, "capaciteMax", suite, ed.capaciteMax, ce, erreur)
                    || !xEntier(a, "nbPieces", suite, ed.nbPieces, ce, erreur)
                    || !xEntier(a, "nbChambres", suite, ed.nbChambres, ce, erreur)
                    || !xNombre(a, "supplementService", false, ed.supplementService, ce, erreur)
                    || !xTexte(a, "typePiece", piece, ed.typePiece, ce, erreur)
                    || !xEntier(a, "capaciteAccueil", piece, ed.capaciteAccueil, ce, erreur))
                    return false;

                while (x.readNextStartElement()) {
                    // ------------------------------------------------------------ <atout>
                    if (x.name() == QLatin1String("atout")) {
                        ed.atouts << x.readElementText().trimmed();
                    // ------------------------------------------------------ <reservation>
                    } else if (x.name() == QLatin1String("reservation")) {
                        const QString cr = xmlCtx(Persistance::tr("%1, réservation n°%2").arg(ce).arg(ed.reservations.size() + 1), x);
                        const QXmlStreamAttributes ra = x.attributes();
                        ReservationD rd;
                        if (!xTexte(ra, "client", true, rd.client, cr, erreur)
                            || !xDate(ra, "arrivee", rd.arrivee, cr, erreur)
                            || !xDate(ra, "depart", rd.depart, cr, erreur)
                            || !xEntier(ra, "nbPersonnes", true, rd.nbPersonnes, cr, erreur))
                            return false;
                        while (x.readNextStartElement()) {
                            if (x.name() != QLatin1String("option"))
                                return inattendu(x, cr, erreur);
                            const QString co = xmlCtx(Persistance::tr("%1, option n°%2").arg(cr).arg(rd.options.size() + 1), x);
                            const QXmlStreamAttributes oa = x.attributes();
                            OptionD od;
                            if (!xTexte(oa, "type", true, od.type, co, erreur)
                                || !xNombre(oa, "prix", true, od.prix, co, erreur)
                                || !xEntier(oa, "nbTrajets", od.type == QLatin1String("navette"), od.nbTrajets, co, erreur))
                                return false;
                            rd.options.append(od);
                            x.skipCurrentElement();
                        }
                        ed.reservations.append(rd);
                    } else {
                        return inattendu(x, ce, erreur);
                    }
                }
                d.espaces.append(ed);
            }
        } else {
            return inattendu(x, ctxFichier, erreur);
        }
    }

    if (x.hasError()) {
        erreur = Persistance::tr("XML invalide (ligne %1) : %2").arg(x.lineNumber()).arg(x.errorString());
        return false;
    }
    return true;
}

// ===========================================================================
// 8. XML : écriture (QXmlStreamWriter)
// ===========================================================================

QString nombre(double v)
{
    return QString::number(v, 'g', 12);   // point décimal, sans zéros inutiles
}

QByteArray ecrireXml(const HotelD &d)
{
    QByteArray octets;
    QXmlStreamWriter w(&octets);
    w.setAutoFormatting(true);
    w.setAutoFormattingIndent(2);
    w.writeStartDocument();   // <?xml version="1.0" encoding="UTF-8"?>

    w.writeStartElement(QStringLiteral("hotel"));
    w.writeAttribute(QStringLiteral("format"), QString::fromLatin1(FORMAT));
    w.writeAttribute(QStringLiteral("version"), QString::number(VERSION));
    w.writeAttribute(QStringLiteral("nom"), d.nom);

    w.writeStartElement(QStringLiteral("clients"));
    for (const ClientD &c : d.clients) {
        w.writeEmptyElement(QStringLiteral("client"));
        w.writeAttribute(QStringLiteral("id"), c.id);
        w.writeAttribute(QStringLiteral("nom"), c.nom);
        w.writeAttribute(QStringLiteral("prenom"), c.prenom);
        w.writeAttribute(QStringLiteral("email"), c.email);
        w.writeAttribute(QStringLiteral("telephone"), c.telephone);
    }
    w.writeEndElement();   // clients

    w.writeStartElement(QStringLiteral("espaces"));
    for (const EspaceD &e : d.espaces) {
        w.writeStartElement(QStringLiteral("espace"));
        w.writeAttribute(QStringLiteral("type"), e.type);
        w.writeAttribute(QStringLiteral("nom"), e.nom);
        w.writeAttribute(QStringLiteral("prix"), nombre(e.prix));
        if (e.type == QLatin1String("chambre")) {
            w.writeAttribute(QStringLiteral("bureau"), e.bureau ? QStringLiteral("true") : QStringLiteral("false"));
            w.writeAttribute(QStringLiteral("litDouble"), e.litDouble ? QStringLiteral("true") : QStringLiteral("false"));
        } else if (e.type == QLatin1String("suite")) {
            w.writeAttribute(QStringLiteral("capaciteMax"), QString::number(e.capaciteMax));
            w.writeAttribute(QStringLiteral("nbPieces"), QString::number(e.nbPieces));
            w.writeAttribute(QStringLiteral("nbChambres"), QString::number(e.nbChambres));
            w.writeAttribute(QStringLiteral("supplementService"), nombre(e.supplementService));
        } else {
            w.writeAttribute(QStringLiteral("typePiece"), e.typePiece);
            w.writeAttribute(QStringLiteral("capaciteAccueil"), QString::number(e.capaciteAccueil));
        }
        for (const QString &atout : e.atouts)
            w.writeTextElement(QStringLiteral("atout"), atout);

        for (const ReservationD &r : e.reservations) {
            w.writeStartElement(QStringLiteral("reservation"));
            w.writeAttribute(QStringLiteral("client"), r.client);
            w.writeAttribute(QStringLiteral("arrivee"), r.arrivee.toString(QStringLiteral("yyyy-MM-dd")));
            w.writeAttribute(QStringLiteral("depart"), r.depart.toString(QStringLiteral("yyyy-MM-dd")));
            w.writeAttribute(QStringLiteral("nbPersonnes"), QString::number(r.nbPersonnes));
            for (const OptionD &op : r.options) {
                w.writeEmptyElement(QStringLiteral("option"));
                w.writeAttribute(QStringLiteral("type"), op.type);
                w.writeAttribute(QStringLiteral("prix"), nombre(op.prix));
                if (op.type == QLatin1String("navette"))
                    w.writeAttribute(QStringLiteral("nbTrajets"), QString::number(op.nbTrajets));
            }
            w.writeEndElement();   // reservation
        }
        w.writeEndElement();   // espace
    }
    w.writeEndElement();   // espaces
    w.writeEndElement();   // hotel
    w.writeEndDocument();
    return octets;
}

// ===========================================================================
// 9. Fichiers
// ===========================================================================

bool lireFichier(const QString &chemin, QByteArray &octets, QString &erreur)
{
    QFile f(chemin);
    if (!f.open(QIODevice::ReadOnly)) {
        erreur = Persistance::tr("Impossible d'ouvrir « %1 » : %2").arg(chemin, f.errorString());
        return false;
    }
    octets = f.readAll();
    return true;
}

// QSaveFile écrit dans un fichier temporaire puis le renomme : si l'écriture
// échoue, l'ancien fichier n'est pas abîmé.
bool ecrireFichier(const QString &chemin, const QByteArray &octets, QString &erreur)
{
    QSaveFile f(chemin);
    if (!f.open(QIODevice::WriteOnly)) {
        erreur = Persistance::tr("Impossible d'écrire « %1 » : %2").arg(chemin, f.errorString());
        return false;
    }
    f.write(octets);
    if (!f.commit()) {
        erreur = Persistance::tr("Impossible d'écrire « %1 » : %2").arg(chemin, f.errorString());
        return false;
    }
    return true;
}

} // namespace

// ===========================================================================
// API publique
// ===========================================================================

bool Persistance::importerJson(Hotel &hotel, const QString &chemin, QString *erreur)
{
    QString err;
    QByteArray octets;
    HotelD d;
    const bool ok = lireFichier(chemin, octets, err) && lireJson(octets, d, err) && construire(d, hotel, err);
    if (!ok && erreur)
        *erreur = err;
    return ok;
}

bool Persistance::exporterJson(const Hotel &hotel, const QString &chemin, QString *erreur)
{
    QString err;
    HotelD d;
    const bool ok = extraire(hotel, d, err) && ecrireFichier(chemin, ecrireJson(d), err);
    if (!ok && erreur)
        *erreur = err;
    return ok;
}

bool Persistance::importerXml(Hotel &hotel, const QString &chemin, QString *erreur)
{
    QString err;
    QByteArray octets;
    HotelD d;
    const bool ok = lireFichier(chemin, octets, err) && lireXml(octets, d, err) && construire(d, hotel, err);
    if (!ok && erreur)
        *erreur = err;
    return ok;
}

bool Persistance::exporterXml(const Hotel &hotel, const QString &chemin, QString *erreur)
{
    QString err;
    HotelD d;
    const bool ok = extraire(hotel, d, err) && ecrireFichier(chemin, ecrireXml(d), err);
    if (!ok && erreur)
        *erreur = err;
    return ok;
}

bool Persistance::ouvrir(Hotel &hotel, const QString &chemin, QString *erreur)
{
    const QString ext = QFileInfo(chemin).suffix().toLower();
    if (ext == QLatin1String("json"))
        return importerJson(hotel, chemin, erreur);
    if (ext == QLatin1String("xml"))
        return importerXml(hotel, chemin, erreur);
    if (erreur)
        *erreur = tr("Extension non reconnue : .json ou .xml attendu.");
    return false;
}

bool Persistance::enregistrer(const Hotel &hotel, const QString &chemin, QString *erreur)
{
    const QString ext = QFileInfo(chemin).suffix().toLower();
    if (ext == QLatin1String("json"))
        return exporterJson(hotel, chemin, erreur);
    if (ext == QLatin1String("xml"))
        return exporterXml(hotel, chemin, erreur);
    if (erreur)
        *erreur = tr("Extension non reconnue : .json ou .xml attendu.");
    return false;
}
