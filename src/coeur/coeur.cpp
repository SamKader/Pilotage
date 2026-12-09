#include "coeur.h"

namespace pilotage {

Coeur::Coeur()
    : _boutons(0),
      _fronts(0),
      _delai_failsafe(500),
      _derniere_trame(0),
      _trames(0),
      _connecte(false),
      _urgence(false) {
  for (uint8_t i = 0; i < NB_AXES; i++) _axes[i] = 0;
}

void Coeur::remettre_a_zero() {
  for (uint8_t i = 0; i < NB_AXES; i++) _axes[i] = 0;
  _boutons = 0;
  _fronts = 0;
}

void Coeur::recevoir(uint8_t octet, uint32_t maintenant) {
  if (_decodeur.pousser(octet)) traiter_trame(maintenant);
}

void Coeur::traiter_trame(uint32_t maintenant) {
  _trames++;
  _derniere_trame = maintenant;
  _connecte = true;

  switch (_decodeur.type()) {
    case MSG_COMMANDE: {
      if (_decodeur.longueur() != CU_LONGUEUR_COMMANDE) return;
      const uint8_t* d = _decodeur.donnees();
      for (uint8_t i = 0; i < NB_AXES; i++) {
        int v = (int8_t)d[i];
        if (v < -100) v = -100;
        if (v > 100) v = 100;
        _axes[i] = (int8_t)v;
      }
      uint16_t nouveaux = (uint16_t)d[4] | ((uint16_t)d[5] << 8);
      _fronts |= (uint16_t)(nouveaux & ~_boutons);
      _boutons = nouveaux;
      break;
    }
    case MSG_ARRET_URGENCE:
      _urgence = true;
      remettre_a_zero();
      break;
    case MSG_REARMER:
      _urgence = false;
      break;
    default:
      break;  // type inconnu : ignore (compatibilite avec les versions futures)
  }
}

void Coeur::tick(uint32_t maintenant) {
  if (_connecte && (uint32_t)(maintenant - _derniere_trame) > _delai_failsafe) {
    _connecte = false;
    remettre_a_zero();
  }
}

int Coeur::axe(uint8_t numero) const {
  if (numero >= NB_AXES || !_connecte || _urgence) return 0;
  return _axes[numero];
}

bool Coeur::maintenu(uint8_t bouton) const {
  if (bouton > 15 || !_connecte || _urgence) return false;
  return (_boutons >> bouton) & 1;
}

bool Coeur::appui(uint8_t bouton) {
  if (bouton > 15) return false;
  uint16_t masque = (uint16_t)(1u << bouton);
  bool resultat = (_fronts & masque) != 0;
  _fronts &= (uint16_t)~masque;
  return resultat && _connecte && !_urgence;
}

}  // namespace pilotage
