#ifndef NOEUD_H
#define NOEUD_H


/**
 * @brief Permet la redirection du pointeur dans QModelIndex
 *
 * @author Hicham
 */
class Noeud {

  protected :
    Noeud* parentNoeud;

  public :
    Noeud(Noeud* parent = nullptr);

    Noeud* parent() const;
    virtual int nbEnfants() const = 0;
    virtual Noeud* enfant(int i) const = 0;

    virtual ~Noeud();

    void setParent(Noeud*);
};

#endif // NOEUD_H