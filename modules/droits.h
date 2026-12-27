#ifndef DROITS_H
#define DROITS_H

#include <QMessageBox>
#include <QWidget>

#include "SessionManager.h"

// Verifie le droit d'ecriture juste avant une action (ajout, modification, suppression...).
// Griser les boutons ne suffit pas : icones des tableaux, glisser deposer et raccourcis
// appellent aussi ces actions.
inline bool ecritureRefusee(QWidget *parent, SessionManager::Module module)
{
    if (SessionManager::getInstance().peutModifier(module))
        return false;
    QMessageBox::warning(parent, "Lecture seule",
                         "Votre rôle (" + SessionManager::getInstance().roleName()
                             + ") ne permet pas de modifier ce module.\n"
                             "Connectez-vous avec un compte administrateur.");
    return true;
}

#endif // DROITS_H
