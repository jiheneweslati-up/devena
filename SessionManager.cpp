#include "SessionManager.h"

SessionManager& SessionManager::getInstance()
{
    static SessionManager instance;
    return instance;
}

void SessionManager::setEmployee(const QString& id, const QString& nom,
                                  const QString& prenom, const QString& poste)
{
    m_id       = id;
    m_nom      = nom;
    m_prenom   = prenom;
    m_poste    = poste;
    m_loggedIn = true;
}

void SessionManager::clear()
{
    m_id.clear();
    m_nom.clear();
    m_prenom.clear();
    m_poste.clear();
    m_loggedIn = false;
}

bool    SessionManager::isLoggedIn() const { return m_loggedIn; }
QString SessionManager::getId()      const { return m_id;       }
QString SessionManager::getNom()     const { return m_nom;      }
QString SessionManager::getPrenom()  const { return m_prenom;   }
QString SessionManager::getPoste()   const { return m_poste;    }

QString SessionManager::posteName() const
{
    if (m_poste == "ADMIN") return "Administrateur";
    if (m_poste == "EV01") return "Jury IA";
    if (m_poste == "EV02") return "Jury Web";
    if (m_poste == "EV03") return "Jury IoT";
    if (m_poste == "EV04") return "Jury Sécurité";
    return m_poste;   // fallback: return raw code
}

// ---------------------------------------------------------------------------
// Droits d'acces
//   ADMIN        : tous les modules, lecture et ecriture (gestion des employes).
//   EV01..EV04   : jurys -> pas d'acces au module Employes ; lecture seule sur
//                  Participants, Equipes, Projets ; lecture/ecriture sur Evaluations.
//   autre / vide : tableau de bord uniquement.
// ---------------------------------------------------------------------------
bool SessionManager::isAdmin() const { return m_loggedIn && m_poste.trimmed().toUpper() == "ADMIN"; }

QString SessionManager::roleName() const { return posteName(); }

bool SessionManager::peutAcceder(Module m) const
{
    if (!m_loggedIn) return false;
    if (isAdmin()) return true;
    if (m == Module::Dashboard) return true;
    const QString p = m_poste.trimmed().toUpper();
    const bool jury = (p == "EV01" || p == "EV02" || p == "EV03" || p == "EV04");
    if (!jury) return false;
    return m != Module::Employes;
}

bool SessionManager::peutModifier(Module m) const
{
    if (!peutAcceder(m)) return false;
    if (isAdmin()) return true;
    return m == Module::Evaluations;      // un jury ne modifie que les evaluations
}

SessionManager::Module SessionManager::moduleDepuisNom(const QString &nom, bool *ok)
{
    if (ok) *ok = true;
    if (nom.contains("Tableau",  Qt::CaseInsensitive)) return Module::Dashboard;
    if (nom.contains("Employ",   Qt::CaseInsensitive)) return Module::Employes;
    if (nom.contains("quipe",    Qt::CaseInsensitive)) return Module::Equipes;
    if (nom.contains("Projet",   Qt::CaseInsensitive)) return Module::Projets;
    if (nom.contains("Particip", Qt::CaseInsensitive)) return Module::Participants;
    if (nom.contains("valuation",Qt::CaseInsensitive)) return Module::Evaluations;
    if (ok) *ok = false;
    return Module::Dashboard;
}
