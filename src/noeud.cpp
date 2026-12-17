#include "noeud.h"

/**
 * Noeud est la base de l'arbre exposé à Qt par Hotel (Espace -> Reservation -> Option).
 * Chaque noeud connaît seulement son parent ; ses enfants sont fournis par les
 * classes filles via nbEnfants() / enfant(i).
 */

Noeud::Noeud(Noeud* parent)
    : parentNoeud(parent)
{
}

// Destructeur virtuel : indispensable pour que « delete » sur un Noeud*
// détruise bien l'objet réel (Espace, Reservation ou Option).
Noeud::~Noeud() = default;

Noeud* Noeud::parent() const
{
    return parentNoeud;
}

void Noeud::setParent(Noeud* parent)
{
    parentNoeud = parent;
}
