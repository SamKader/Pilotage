# Protocole CU — brouillon v0

Format binaire utilisé entre l'appareil de pilotage et la librairie Pilotage.
Statut : brouillon, à compléter pendant la phase 0 (annonce des capacités, paramètres, télémétrie).

## Trame

| Octet | Champ | Description |
| --- | --- | --- |
| 0 | `0xC5` | Synchronisation |
| 1 | longueur | Nombre d'octets de données, 0 à 16 |
| 2 | type | Type de message |
| 3 … 3+n−1 | données | Selon le type |
| 3+n | CRC bas | CRC16-CCITT (0x1021, init 0xFFFF) sur longueur, type et données |
| 4+n | CRC haut | |

Taille maximale : 21 octets. Une trame au CRC faux est ignorée et comptée comme erreur.

## Messages

| Type | Nom | Données |
| --- | --- | --- |
| `0x01` | COMMANDE | 4 axes en `int8` (−100 à 100 : X, Y, X2, Y2) puis boutons en `uint16` petit-boutiste (bit 0 = A, 1 = B, 2 = X, 3 = Y, 4 = LB, 5 = RB, 6 = Select, 7 = Start) |
| `0x02` | ARRET_URGENCE | aucune ; moteurs coupés jusqu'à REARMER |
| `0x03` | REARMER | aucune |

Les types inconnus sont ignorés, pour rester compatible avec les versions futures.

## Règles de liaison

- L'appareil de pilotage envoie COMMANDE environ 30 fois par seconde, même si rien ne change.
- Sans trame valide pendant le délai du failsafe (500 ms par défaut), le robot passe à l'arrêt.
- Vecteur de test du CRC : `"123456789"` → `0x29B1`.

## À définir

- Annonce des capacités du robot (nom, entrées, paramètres) à la connexion.
- Lecture et écriture des paramètres.
- Télémétrie (batterie, état).
- Version du protocole échangée à la connexion.
