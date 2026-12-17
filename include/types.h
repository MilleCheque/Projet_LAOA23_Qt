#ifndef TYPES_H
#define TYPES_H

/**
 * @file types.h
 * @author Hicham, Daouda
 * @brief Énumérations partagées par les classes d'espaces.
 *
 * Ce fichier ne contient AUCUNE classe : uniquement deux énumérations.
 * Il est inclus par suite.h et piecePrivatisable.h (inclusion complète
 * obligatoire, car ces énumérations sont utilisées par valeur, notamment
 * dans QList<Specificite>).
 *
 * Choix : « enum class » (énumération fortement typée).
 *  - Les valeurs ne polluent pas l'espace de noms global
 *    (« Piscine » et « Salon » restent utilisables ailleurs).
 *  - On les écrit toujours avec leur préfixe : Specificite::Piano.
 *  - Pas de conversion implicite vers int : pour stocker en base de données
 *    ou afficher, utiliser static_cast<int>(valeur).
 */

/**
 * @brief Atouts (spécificités) d'une suite ou d'une pièce privatisable.
 *
 * Attention : PiscineIntegree est un ATOUT de l'espace (inclus dans le prix).
 * Ce n'est pas l'option payante PiscinePrivee (classe Option).
 */
enum class Specificite {
    PiscineIntegree,
    Piano,
    Balcon,
    Terrasse,
    Salon
};

/**
 * @brief Type d'une pièce privatisable.
 */
enum class TypePiece {
    Piscine,
    SalleDeFetes,
    SalleDeReunion
};

#endif // TYPES_H
