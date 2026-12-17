#ifndef PERSISTANCE_H
#define PERSISTANCE_H

#include <QCoreApplication>   // Q_DECLARE_TR_FUNCTIONS
#include <QString>

class Hotel;

/**
 * @file persistance.h
 * @author Hicham, Daouda
 * @brief Import / export d'un hôtel complet vers des fichiers JSON ou XML.
 *
 * Les deux formats décrivent exactement la même structure, qui suit l'arbre
 * du modèle : Hôtel -> Espaces -> Réservations -> Options (plus la liste des
 * clients, référencés par leur identifiant).
 *
 * Format JSON « maison » (extension .json) :
 * @code
 * {
 *   "format": "laoa23-hotel", "version": 1, "nom": "Hôtel LAOA23",
 *   "clients": [ { "id": "C001", "nom": "Dupont", "prenom": "Marie",
 *                  "email": "m@x.fr", "telephone": "06 12 34 56 78" } ],
 *   "espaces": [
 *     { "type": "chambre", "nom": "Chambre 101", "prix": 80,
 *       "bureau": true, "litDouble": false,
 *       "reservations": [
 *         { "client": "C001", "arrivee": "2026-12-20", "depart": "2026-12-23",
 *           "nbPersonnes": 1,
 *           "options": [ { "type": "petitDejeuner", "prix": 12 } ] } ] },
 *     { "type": "suite", "nom": "Suite royale", "prix": 300, "capaciteMax": 4,
 *       "nbPieces": 3, "nbChambres": 2, "atouts": ["piano", "balcon"],
 *       "supplementService": 50, "reservations": [] },
 *     { "type": "piece", "nom": "Piscine", "prix": 150,
 *       "typePiece": "piscine", "capaciteAccueil": 15, "atouts": [],
 *       "reservations": [] }
 *   ]
 * }
 * @endcode
 *
 * Valeurs admises :
 *  - type d'espace  : "chambre", "suite", "piece" ;
 *  - typePiece      : "piscine", "salleDeFetes", "salleDeReunion" ;
 *  - atouts         : "piscineIntegree", "piano", "balcon", "terrasse", "salon" ;
 *  - type d'option  : "petitDejeuner", "parking", "piscinePrivee", "navette"
 *                     (la navette demande en plus "nbTrajets") ;
 *  - dates          : "AAAA-MM-JJ" ; la période est [arrivee, depart[.
 *
 * Le format XML (extension .xml) est le même, en éléments et attributs
 * (voir exemples/hotel_exemple.xml).
 *
 * Principe de l'import (« tout ou rien ») :
 *  1. le fichier est lu et converti en une structure intermédiaire neutre ;
 *  2. un hôtel TEMPORAIRE est construit avec les méthodes habituelles de
 *     Hotel (ajouterClient, ajouterEspace, ajouterReservation...), donc avec
 *     TOUTES les règles métier (chevauchement, capacité, séjour minimum...) ;
 *  3. seulement si tout est valide, son contenu remplace celui de l'hôtel réel.
 * En cas d'erreur, l'hôtel actuel n'est pas modifié et un message précis est renvoyé
 * (ex. « Espace n°2 « Suite royale », réservation n°1 : ... »).
 */
class Persistance
{
    Q_DECLARE_TR_FUNCTIONS(Persistance)

public:
    /// Importe un fichier .json ou .xml (choisi d'après l'extension).
    static bool ouvrir(Hotel &hotel, const QString &chemin, QString *erreur);

    /// Exporte vers un fichier .json ou .xml (choisi d'après l'extension).
    static bool enregistrer(const Hotel &hotel, const QString &chemin, QString *erreur);

    static bool importerJson(Hotel &hotel, const QString &chemin, QString *erreur);
    static bool exporterJson(const Hotel &hotel, const QString &chemin, QString *erreur);
    static bool importerXml(Hotel &hotel, const QString &chemin, QString *erreur);
    static bool exporterXml(const Hotel &hotel, const QString &chemin, QString *erreur);
};

#endif // PERSISTANCE_H
