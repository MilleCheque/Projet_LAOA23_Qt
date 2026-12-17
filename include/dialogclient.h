#ifndef DIALOGCLIENT_H
#define DIALOGCLIENT_H

#include <QDialog>

class QLineEdit;
class QLabel;
class Client;

/**
 * @author Hicham, Daouda
 * @brief Boîte de dialogue de saisie d'un nouveau client.
 *
 * Utilisation (voir MainWindow::ajouterClient) :
 *      DialogClient dlg(this);
 *      if (dlg.exec() == QDialog::Accepted) {
 *          Client* c = dlg.creerClient();   // à la charge de l'appelant
 *          ...
 *      }
 *
 * Le dialogue ne contrôle que la saisie (champs obligatoires, forme de
 * l'e-mail). Les règles de l'hôtel (identifiant déjà utilisé...) sont
 * contrôlées par Hotel ; leur message est affiché ici via afficherErreur().
 */
class DialogClient : public QDialog
{
    Q_OBJECT

public:
    /**
     * @param parent     fenêtre parente
     * @param aModifier  si non nul : mode « modification » (champs préremplis, identifiant
     *                   verrouillé car il sert de clé). Sinon : mode « nouveau client ».
     */
    explicit DialogClient(QWidget* parent = nullptr, const Client* aModifier = nullptr);

    // Valeurs saisies (pour le mode modification : l'identifiant ne change pas).
    QString nom() const;
    QString prenom() const;
    QString email() const;
    QString telephone() const;

    /// Crée un Client avec les valeurs saisies. L'appelant en devient propriétaire.
    Client* creerClient() const;

    /// Affiche un message d'erreur en rouge dans le dialogue (vide = le masque).
    void afficherErreur(const QString &texte);

    /// Valide la saisie ; ferme le dialogue seulement si elle est correcte.
    void accept() override;

private:
    QLineEdit* editId;
    QLineEdit* editNom;
    QLineEdit* editPrenom;
    QLineEdit* editEmail;
    QLineEdit* editTelephone;
    QLabel* libelleErreur;
};

#endif // DIALOGCLIENT_H
