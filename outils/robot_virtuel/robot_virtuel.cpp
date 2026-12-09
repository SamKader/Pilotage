// Robot virtuel : un faux robot qui tourne sur le PC avec le VRAI coeur Pilotage.
// Il ecoute les trames CU sur le port UDP 4210 et affiche ce que feraient les moteurs.
//
// Compilation (MSYS2 UCRT64) :  voir compiler.sh dans ce dossier
// Lancement                    :  ./robot_virtuel
// Puis, dans un autre terminal :  python outils/manette_xbox.py

#include <stdio.h>
#include <string.h>

#include <chrono>

#include "coeur/coeur.h"
#include "coeur/mixeur.h"

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
typedef int socklen_t;
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
#define closesocket close
typedef int SOCKET;
#define INVALID_SOCKET (-1)
#endif

using namespace pilotage;

static const unsigned short PORT = 4210;

static uint32_t millis_pc() {
  using namespace std::chrono;
  static const steady_clock::time_point debut = steady_clock::now();
  return (uint32_t)duration_cast<milliseconds>(steady_clock::now() - debut).count();
}

// Barre texte de -100 a 100, remplie a partir du centre : ----|####-- = +40 %.
static void barre(char* sortie, int valeur) {
  const int largeur = 21, centre = 10;
  int pos = centre + valeur * centre / 100;
  for (int i = 0; i < largeur; i++) {
    bool rempli = (valeur > 0 && i > centre && i <= pos) || (valeur < 0 && i < centre && i >= pos);
    sortie[i] = (i == centre) ? '|' : (rempli ? '#' : '-');
  }
  sortie[largeur] = '\0';
}

int main() {
#ifdef _WIN32
  WSADATA wsa;
  if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
    printf("Erreur WSAStartup\n");
    return 1;
  }
#endif

  SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);
  if (sock == INVALID_SOCKET) {
    printf("Impossible de creer le socket\n");
    return 1;
  }

  sockaddr_in adresse;
  memset(&adresse, 0, sizeof(adresse));
  adresse.sin_family = AF_INET;
  adresse.sin_addr.s_addr = htonl(INADDR_ANY);
  adresse.sin_port = htons(PORT);
  if (bind(sock, (sockaddr*)&adresse, sizeof(adresse)) != 0) {
    printf("Port UDP %u deja utilise ?\n", PORT);
    return 1;
  }

  printf("Robot virtuel Pilotage - en ecoute sur UDP %u\n", PORT);
  printf("Failsafe : 500 ms. Ctrl+C pour quitter.\n\n");

  Coeur coeur;
  coeur.regler_failsafe(500);
  uint32_t dernier_affichage = 0;

  for (;;) {
    fd_set lecture;
    FD_ZERO(&lecture);
    FD_SET(sock, &lecture);
    timeval attente = {0, 20000};  // 20 ms
    int pret = select((int)sock + 1, &lecture, nullptr, nullptr, &attente);

    if (pret > 0) {
      char tampon[256];
      int n = (int)recv(sock, tampon, sizeof(tampon), 0);
      uint32_t t = millis_pc();
      for (int i = 0; i < n; i++) coeur.recevoir((uint8_t)tampon[i], t);
    }

    uint32_t maintenant = millis_pc();
    coeur.tick(maintenant);

    if (maintenant - dernier_affichage >= 100) {
      dernier_affichage = maintenant;
      int g = 0, d = 0;
      if (coeur.connecte() && !coeur.urgence()) {
        mixer_differentiel(coeur.axe(AXE_Y), coeur.axe(AXE_X), 100, 5, g, d);
      }
      char bg[24], bd[24];
      barre(bg, g);
      barre(bd, d);
      const char* etat = coeur.urgence() ? "URGENCE " : (coeur.connecte() ? "CONNECTE" : "ARRET   ");
      printf("\r[%s] G %4d%% %s  D %4d%% %s  A:%d  trames:%lu err:%u   ", etat, g, bg, d, bd,
             coeur.maintenu(BOUTON_A) ? 1 : 0, (unsigned long)coeur.trames_recues(),
             (unsigned)coeur.erreurs());
      fflush(stdout);
    }
  }

  closesocket(sock);
  return 0;
}
