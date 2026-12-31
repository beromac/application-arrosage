// Arrosage 1 a 8 zones, regle par l'application PC (USB, 115200)
#include <avr/eeprom.h>
const byte CAPTEUR[8] = {A0,A1,A2,A3,A4,A5,A6,A7};
const byte RELAIS[8]  = {3,4,6,7,8,10,11,12};
const byte FLOTTEUR = 2, LED = 5, SERVO_PIN = 9;
const byte DEBUT[6] = {30,45,50,50,55,60}, FIN[6] = {50,65,70,70,75,80};
const unsigned long ARROSAGE = 300000UL, PAUSE = 900000UL, MAX_JOUR = 3600000UL, JOUR = 86400000UL;
struct Reglages { unsigned int magic; byte n, fam[8], plus[8]; int sec[8], hum[8]; } r;
int brut[8], actif = -1, dernier = 7;
bool besoin[8], deja[8], vide = false, drapeauPret = false;
unsigned long tFin[8], cumul[8], tDebut, tJour, tMesure;

void sauver() { eeprom_update_block(&r, (void*)0, sizeof(r)); }
bool etalonne(int z) { return r.sec[z] > 0 && r.hum[z] > 0 && r.sec[z] - r.hum[z] >= 80; }
void drapeau(int us) {
  for (int i = 0; i < 40; i++) { digitalWrite(SERVO_PIN, HIGH); delayMicroseconds(us); digitalWrite(SERVO_PIN, LOW); delay(18); }
}
void fermer() {
  digitalWrite(RELAIS[actif], HIGH);
  cumul[actif] += millis() - tDebut; tFin[actif] = millis(); actif = -1;
}
int lire(int z) {
  analogRead(CAPTEUR[z]); long s = 0;
  for (int i = 0; i < 10; i++) { s += analogRead(CAPTEUR[z]); delay(3); }
  return s / 10;
}
bool permis(int z) {
  return z < r.n && besoin[z] && etalonne(z) && !vide && brut[z] > 100 && brut[z] < 900 && cumul[z] < MAX_JOUR;
}
void etat() {
  Serial.print(F("ARR,")); Serial.print(r.n); Serial.print(','); Serial.print(vide); Serial.print(','); Serial.print(actif);
  for (int z = 0; z < 8; z++) { Serial.print(','); Serial.print(brut[z]); }
  for (int z = 0; z < 8; z++) { Serial.print(','); Serial.print(r.fam[z]); }
  for (int z = 0; z < 8; z++) { Serial.print(','); Serial.print(r.plus[z]); }
  for (int z = 0; z < 8; z++) { Serial.print(','); Serial.print((r.sec[z] > 0) + 2 * (r.hum[z] > 0) + 4 * etalonne(z)); }
  Serial.println();
}
void commande(String s) {
  char c = s.charAt(0);
  if (c == '?') { etat(); return; }
  if (c == 'N') { int n = s.charAt(1) - '0'; if (n >= 1 && n <= 8) { if (actif >= 0) fermer(); r.n = n; sauver(); } return; }
  int z = s.charAt(1) - '0', v = s.charAt(2) - '0';
  if (z < 0 || z > 7) return;
  if (actif >= 0) fermer();
  if (c == 'F' && v >= 0 && v < 6) r.fam[z] = v;
  if (c == 'A' && v >= 0 && v < 5) r.plus[z] = v;
  if (c == 'S') r.sec[z] = lire(z);
  if (c == 'H') r.hum[z] = lire(z);
  if (c == 'T') { digitalWrite(RELAIS[z], LOW); delay(3000); digitalWrite(RELAIS[z], HIGH); return; }
  besoin[z] = false; sauver();
}
void setup() {
  for (int z = 0; z < 8; z++) { digitalWrite(RELAIS[z], HIGH); pinMode(RELAIS[z], OUTPUT); }
  pinMode(LED, OUTPUT); pinMode(SERVO_PIN, OUTPUT); pinMode(FLOTTEUR, INPUT_PULLUP);
  Serial.begin(115200); Serial.setTimeout(50);
  eeprom_read_block(&r, (void*)0, sizeof(r));
  if (r.magic != 0xA221) { memset(&r, 0, sizeof(r)); r.magic = 0xA221; r.n = 1; for (int z = 0; z < 8; z++) r.plus[z] = 2; sauver(); }
}
void loop() {
  if (Serial.available()) commande(Serial.readStringUntil('\n'));
  if (millis() - tMesure < 1000) return;
  tMesure = millis();
  if (millis() - tJour >= JOUR) { tJour = millis(); for (int z = 0; z < 8; z++) cumul[z] = 0; }
  static byte compte = 0;
  bool lu = digitalRead(FLOTTEUR) == HIGH;
  compte = lu == vide ? 0 : compte + 1;
  if (compte >= 3 || !drapeauPret) { vide = lu; compte = 0; drapeauPret = true; drapeau(vide ? 1500 : 600); }
  for (int z = 0; z < 8; z++) {
    brut[z] = lire(z);
    if (!etalonne(z)) continue;
    int h = constrain(map(brut[z], r.sec[z], r.hum[z], 0, 100), 0, 100);
    int d = (r.plus[z] - 2) * 5;
    if (h <= DEBUT[r.fam[z]] + d) besoin[z] = true;
    if (h >= FIN[r.fam[z]] + d) besoin[z] = false;
  }
  if (actif >= 0 && (!permis(actif) || millis() - tDebut >= ARROSAGE)) fermer();
  if (actif < 0) for (int k = 1; k <= 8; k++) {
    int z = (dernier + k) % 8;
    if (permis(z) && (!deja[z] || millis() - tFin[z] >= PAUSE)) {
      actif = z; dernier = z; deja[z] = true; tDebut = millis(); digitalWrite(RELAIS[z], LOW); break;
    }
  }
  digitalWrite(LED, vide);
}
