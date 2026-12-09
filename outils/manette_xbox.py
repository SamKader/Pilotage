"""Pilote un robot Pilotage avec une manette Xbox (ou toute manette reconnue par Windows).

Installation :  pip install pygame pyserial
Utilisation :
    python manette_xbox.py                  -> envoie au robot virtuel (UDP 127.0.0.1:4210)
    python manette_xbox.py --serie COM5     -> envoie a une vraie carte par USB ou HC-05
    python manette_xbox.py --debug          -> affiche les numeros des axes et boutons
    python manette_xbox.py --clavier        -> sans manette : pilotage au clavier

Commandes manette :
    stick gauche  -> AXE_X (virage) et AXE_Y (avance)
    stick droit   -> AXE_X2 et AXE_Y2
    B             -> arret d'urgence
    Start         -> rearmer apres un arret d'urgence

Commandes clavier (cliquer d'abord dans la petite fenetre qui s'ouvre) :
    fleches ou Z Q S D  -> avancer, tourner, reculer
    Espace              -> bouton A
    U                   -> arret d'urgence
    Entree              -> rearmer
    Echap               -> quitter
"""

import argparse
import socket
import struct
import sys
import time

CU_SYNC = 0xC5
MSG_COMMANDE = 0x01
MSG_ARRET_URGENCE = 0x02
MSG_REARMER = 0x03

FREQUENCE_HZ = 30
ZONE_MORTE = 0.08

# Correspondance manette Xbox sous Windows (a verifier avec --debug).
AXE_STICK_G_X, AXE_STICK_G_Y, AXE_STICK_D_X, AXE_STICK_D_Y = 0, 1, 2, 3
BOUTON_B, BOUTON_START = 1, 7
NB_BOUTONS = 8


def crc16(donnees: bytes) -> int:
    """CRC16-CCITT (0x1021, initial 0xFFFF) : identique a src/coeur/crc16.cpp."""
    crc = 0xFFFF
    for octet in donnees:
        crc ^= octet << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) if crc & 0x8000 else (crc << 1)
            crc &= 0xFFFF
    return crc


def trame(type_msg: int, donnees: bytes = b"") -> bytes:
    corps = bytes([len(donnees), type_msg]) + donnees
    return bytes([CU_SYNC]) + corps + struct.pack("<H", crc16(corps))


def trame_commande(axes, boutons: int) -> bytes:
    return trame(MSG_COMMANDE, struct.pack("<4bH", *axes, boutons))


def vers_pourcent(valeur: float, inverser: bool = False) -> int:
    if abs(valeur) < ZONE_MORTE:
        return 0
    v = int(round(valeur * 100))
    v = max(-100, min(100, v))
    return -v if inverser else v


class Envoi:
    def __init__(self, port_serie, hote, port_udp):
        self.serie = None
        self.sock = None
        if port_serie:
            import serial  # pyserial

            self.serie = serial.Serial(port_serie, 9600, timeout=0)
            time.sleep(2)  # l'Uno redemarre a l'ouverture du port
        else:
            self.sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
            self.destination = (hote, port_udp)

    def envoyer(self, donnees: bytes):
        if self.serie:
            self.serie.write(donnees)
        else:
            self.sock.sendto(donnees, self.destination)


def mode_clavier(envoi):
    """Pilotage au clavier, dans une petite fenetre pygame."""
    import pygame

    pygame.init()
    ecran = pygame.display.set_mode((460, 140))
    pygame.display.set_caption("Pilotage - clavier")
    police = pygame.font.SysFont(None, 24)
    horloge = pygame.time.Clock()
    print("Mode clavier : clique dans la fenetre 'Pilotage - clavier', puis utilise les fleches.")

    while True:
        for evenement in pygame.event.get():
            if evenement.type == pygame.QUIT:
                return
            if evenement.type == pygame.KEYDOWN:
                if evenement.key == pygame.K_ESCAPE:
                    return
                if evenement.key == pygame.K_u:
                    envoi.envoyer(trame(MSG_ARRET_URGENCE))
                    print("\n>>> ARRET D'URGENCE")
                if evenement.key in (pygame.K_RETURN, pygame.K_KP_ENTER):
                    envoi.envoyer(trame(MSG_REARMER))
                    print("\n>>> Rearme")

        touches = pygame.key.get_pressed()
        avance = (100 if touches[pygame.K_UP] or touches[pygame.K_z] else 0) - (
            100 if touches[pygame.K_DOWN] or touches[pygame.K_s] else 0
        )
        virage = (100 if touches[pygame.K_RIGHT] or touches[pygame.K_d] else 0) - (
            100 if touches[pygame.K_LEFT] or touches[pygame.K_q] else 0
        )
        boutons = 1 if touches[pygame.K_SPACE] else 0  # bit 0 = bouton A

        envoi.envoyer(trame_commande((virage, avance, 0, 0), boutons))

        ecran.fill((24, 24, 28))
        lignes = [
            f"Avance {avance:4d}   Virage {virage:4d}   A {boutons}",
            "Fleches / ZQSD : piloter    Espace : A",
            "U : urgence    Entree : rearmer    Echap : quitter",
        ]
        for i, texte in enumerate(lignes):
            ecran.blit(police.render(texte, True, (230, 230, 230)), (16, 20 + i * 36))
        pygame.display.flip()
        horloge.tick(FREQUENCE_HZ)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--serie", help="port serie, ex. COM5 ou /dev/ttyUSB0")
    parser.add_argument("--hote", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=4210)
    parser.add_argument("--debug", action="store_true")
    parser.add_argument("--clavier", action="store_true", help="piloter au clavier, sans manette")
    parser.add_argument("--axe-x", type=int, default=AXE_STICK_G_X, help="numero de l'axe du virage")
    parser.add_argument("--axe-y", type=int, default=AXE_STICK_G_Y, help="numero de l'axe de l'avance")
    parser.add_argument("--axe-x2", type=int, default=AXE_STICK_D_X)
    parser.add_argument("--axe-y2", type=int, default=AXE_STICK_D_Y)
    args = parser.parse_args()

    if args.clavier:
        envoi = Envoi(args.serie, args.hote, args.port)
        print("Envoi vers", args.serie or f"{args.hote}:{args.port}")
        mode_clavier(envoi)
        print("Arret. Le robot coupera ses moteurs apres le delai du failsafe.")
        return

    import pygame

    pygame.init()
    pygame.joystick.init()
    if pygame.joystick.get_count() == 0:
        sys.exit("Aucune manette detectee. Branche la manette Xbox puis relance.")
    manette = pygame.joystick.Joystick(0)
    manette.init()
    print(f"Manette : {manette.get_name()}  ({manette.get_numaxes()} axes, {manette.get_numbuttons()} boutons)")

    envoi = Envoi(args.serie, args.hote, args.port)
    print("Envoi vers", args.serie or f"{args.hote}:{args.port}", "- Ctrl+C pour quitter")

    b_avant = start_avant = False
    periode = 1.0 / FREQUENCE_HZ
    try:
        while True:
            pygame.event.pump()

            if args.debug:
                axes_bruts = [round(manette.get_axis(i), 2) for i in range(manette.get_numaxes())]
                chapeaux = [manette.get_hat(i) for i in range(manette.get_numhats())]
                appuyes = [i for i in range(manette.get_numbuttons()) if manette.get_button(i)]
                print(f"\raxes {axes_bruts}  croix {chapeaux}  boutons {appuyes}        ", end="")
                time.sleep(periode)
                continue

            def lire_axe(numero, inverser=False):
                if numero < manette.get_numaxes():
                    return vers_pourcent(manette.get_axis(numero), inverser)
                return 0

            axes = [
                lire_axe(args.axe_x),
                lire_axe(args.axe_y, inverser=True),  # haut = avance
                lire_axe(args.axe_x2),
                lire_axe(args.axe_y2, inverser=True),
            ]
            # Si le stick gauche ne donne rien, on utilise la croix directionnelle
            # (cas des manettes generiques en mode numerique).
            if axes[0] == 0 and axes[1] == 0 and manette.get_numhats() > 0:
                croix_x, croix_y = manette.get_hat(0)
                axes[0], axes[1] = croix_x * 100, croix_y * 100
            axes = tuple(axes)
            boutons = 0
            for i in range(min(NB_BOUTONS, manette.get_numbuttons())):
                if manette.get_button(i):
                    boutons |= 1 << i

            b = bool(manette.get_button(BOUTON_B))
            start = bool(manette.get_button(BOUTON_START))
            if b and not b_avant:
                envoi.envoyer(trame(MSG_ARRET_URGENCE))
                print("\n>>> ARRET D'URGENCE")
            if start and not start_avant:
                envoi.envoyer(trame(MSG_REARMER))
                print("\n>>> Rearme")
            b_avant, start_avant = b, start

            envoi.envoyer(trame_commande(axes, boutons))
            print(f"\rX {axes[0]:4d}  Y {axes[1]:4d}  boutons {boutons:08b}   ", end="")
            time.sleep(periode)
    except KeyboardInterrupt:
        print("\nArret. Le robot coupera ses moteurs apres le delai du failsafe.")


if __name__ == "__main__":
    main()
