// Tests du coeur de Pilotage, executes sur le PC : pio test -e native
#include <Pilotage.h>
#include <string.h>
#include <unity.h>

using namespace pilotage;

void setUp() {}
void tearDown() {}

// Envoie une trame de commande au coeur.
static void envoyer_commande(Coeur& c, int8_t x, int8_t y, uint16_t boutons, uint32_t t) {
  uint8_t d[CU_LONGUEUR_COMMANDE] = {(uint8_t)x, (uint8_t)y, 0, 0, (uint8_t)(boutons & 0xFF),
                                     (uint8_t)(boutons >> 8)};
  uint8_t trame[CU_TRAME_MAX];
  size_t n = encoder_trame(MSG_COMMANDE, d, CU_LONGUEUR_COMMANDE, trame, sizeof(trame));
  for (size_t i = 0; i < n; i++) c.recevoir(trame[i], t);
}

static void envoyer_simple(Coeur& c, uint8_t type, uint32_t t) {
  uint8_t trame[CU_TRAME_MAX];
  size_t n = encoder_trame(type, nullptr, 0, trame, sizeof(trame));
  for (size_t i = 0; i < n; i++) c.recevoir(trame[i], t);
}

// --- CRC ---------------------------------------------------------------

void test_crc16_vecteur_reference() {
  const char* texte = "123456789";
  TEST_ASSERT_EQUAL_HEX16(0x29B1, crc16((const uint8_t*)texte, strlen(texte)));
}

// --- Trames ------------------------------------------------------------

void test_trame_aller_retour() {
  uint8_t d[3] = {10, 20, 30};
  uint8_t trame[CU_TRAME_MAX];
  size_t n = encoder_trame(0x42, d, 3, trame, sizeof(trame));
  TEST_ASSERT_EQUAL(8, n);

  Decodeur dec;
  bool ok = false;
  for (size_t i = 0; i < n; i++) ok = dec.pousser(trame[i]);
  TEST_ASSERT_TRUE(ok);
  TEST_ASSERT_EQUAL_HEX8(0x42, dec.type());
  TEST_ASSERT_EQUAL(3, dec.longueur());
  TEST_ASSERT_EQUAL_UINT8_ARRAY(d, dec.donnees(), 3);
}

void test_trame_crc_faux_rejetee() {
  uint8_t d[2] = {1, 2};
  uint8_t trame[CU_TRAME_MAX];
  size_t n = encoder_trame(MSG_COMMANDE, d, 2, trame, sizeof(trame));
  trame[3] ^= 0xFF;  // on abime une donnee

  Decodeur dec;
  bool ok = false;
  for (size_t i = 0; i < n; i++) ok = dec.pousser(trame[i]);
  TEST_ASSERT_FALSE(ok);
  TEST_ASSERT_EQUAL(1, dec.erreurs());
}

void test_resynchronisation_apres_bruit() {
  Decodeur dec;
  const uint8_t bruit[] = {0x00, 0xFF, 0x13, 0x37};
  for (uint8_t b : bruit) dec.pousser(b);

  uint8_t trame[CU_TRAME_MAX];
  size_t n = encoder_trame(MSG_REARMER, nullptr, 0, trame, sizeof(trame));
  bool ok = false;
  for (size_t i = 0; i < n; i++) ok = dec.pousser(trame[i]);
  TEST_ASSERT_TRUE(ok);
}

// --- Coeur ---------------------------------------------------------------

void test_axes_recus() {
  Coeur c;
  envoyer_commande(c, -50, 80, 0, 0);
  TEST_ASSERT_TRUE(c.connecte());
  TEST_ASSERT_EQUAL(-50, c.axe(AXE_X));
  TEST_ASSERT_EQUAL(80, c.axe(AXE_Y));
}

void test_failsafe_coupe_apres_delai() {
  Coeur c;
  envoyer_commande(c, 0, 100, 0, 1000);
  c.tick(1400);
  TEST_ASSERT_TRUE(c.connecte());
  c.tick(1501);
  TEST_ASSERT_FALSE(c.connecte());
  TEST_ASSERT_EQUAL(0, c.axe(AXE_Y));
}

void test_arret_urgence_et_rearmement() {
  Coeur c;
  envoyer_commande(c, 0, 100, 0, 0);
  envoyer_simple(c, MSG_ARRET_URGENCE, 10);
  TEST_ASSERT_TRUE(c.urgence());
  envoyer_commande(c, 0, 100, 0, 20);
  TEST_ASSERT_EQUAL(0, c.axe(AXE_Y));  // ignore tant que non rearme
  envoyer_simple(c, MSG_REARMER, 30);
  envoyer_commande(c, 0, 100, 0, 40);
  TEST_ASSERT_EQUAL(100, c.axe(AXE_Y));
}

void test_appui_une_seule_fois() {
  Coeur c;
  envoyer_commande(c, 0, 0, 1 << BOUTON_A, 0);
  envoyer_commande(c, 0, 0, 1 << BOUTON_A, 30);  // toujours enfonce
  TEST_ASSERT_TRUE(c.appui(BOUTON_A));
  TEST_ASSERT_FALSE(c.appui(BOUTON_A));
  TEST_ASSERT_TRUE(c.maintenu(BOUTON_A));
}

// --- Mixeur --------------------------------------------------------------

void test_mixeur_tout_droit() {
  int g, d;
  mixer_differentiel(100, 0, 100, 5, g, d);
  TEST_ASSERT_EQUAL(100, g);
  TEST_ASSERT_EQUAL(100, d);
}

void test_mixeur_rotation_sur_place() {
  int g, d;
  mixer_differentiel(0, 100, 100, 5, g, d);
  TEST_ASSERT_EQUAL(100, g);
  TEST_ASSERT_EQUAL(-100, d);
}

void test_mixeur_saturation_et_vitesse_max() {
  int g, d;
  mixer_differentiel(100, 100, 50, 5, g, d);  // 200 / 0 -> 100 / 0 -> 50 / 0
  TEST_ASSERT_EQUAL(50, g);
  TEST_ASSERT_EQUAL(0, d);
}

void test_mixeur_zone_morte() {
  int g, d;
  mixer_differentiel(3, -4, 100, 5, g, d);
  TEST_ASSERT_EQUAL(0, g);
  TEST_ASSERT_EQUAL(0, d);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_crc16_vecteur_reference);
  RUN_TEST(test_trame_aller_retour);
  RUN_TEST(test_trame_crc_faux_rejetee);
  RUN_TEST(test_resynchronisation_apres_bruit);
  RUN_TEST(test_axes_recus);
  RUN_TEST(test_failsafe_coupe_apres_delai);
  RUN_TEST(test_arret_urgence_et_rearmement);
  RUN_TEST(test_appui_une_seule_fois);
  RUN_TEST(test_mixeur_tout_droit);
  RUN_TEST(test_mixeur_rotation_sur_place);
  RUN_TEST(test_mixeur_saturation_et_vitesse_max);
  RUN_TEST(test_mixeur_zone_morte);
  return UNITY_END();
}
