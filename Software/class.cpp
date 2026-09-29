class Joystick {
  private:
    int tasterPin;
    int xPin;
    int yPin;
    int xWert;
    int yWert;
    bool entprellterZustand;
    unsigned long letzteAenderung;   
    unsigned long druckBeginn;
    bool gedruecktGemeldet;
    static const unsigned long entprellZeit = 50; // 50 ms Entprellzeit
    static const unsigned long langeDruckZeit = 1000; // 1 Sekunde für langen Druck

  public:
    Joystick(int tasterPin, int xPin, int yPin)
      : tasterPin(tasterPin), xPin(xPin), yPin(yPin), xWert(0), yWert(0),
        entprellterZustand(false), letzteAenderung(0), druckBeginn(0), gedruecktGemeldet(true) {
      pinMode(tasterPin, INPUT_PULLUP);
    }

    void aktualisiere() {		// entspricht der Methode check()
      bool aktuellerZustand = !digitalRead(tasterPin); // Negation für negative Logik
      unsigned long aktuelleZeit = millis();

      if (aktuellerZustand != entprellterZustand && (aktuelleZeit - letzteAenderung) > entprellZeit) {
        entprellterZustand = aktuellerZustand;
        letzteAenderung = aktuelleZeit;

        if (entprellterZustand) {   
          druckBeginn = aktuelleZeit;
          gedruecktGemeldet = false;
        }
      }

      xWert = analogRead(xPin);
      yWert = analogRead(yPin);
    }

    bool istGedrueckt() {
      return entprellterZustand;
    }

    int getX() {
      return xWert;
    }

    int getY() {
      return yWert;
    }

    bool wurdeGedrueckt() {     // entspricht wurdeKurzGedrueckt
      if (!entprellterZustand && !gedruecktGemeldet) {
        if (millis() - druckBeginn < langeDruckZeit) {
          gedruecktGemeldet = true;
          return true;  // 
        }
      }
      return false;
    }

    bool wurdeLangeGedrueckt() {
      if (entprellterZustand && !gedruecktGemeldet) {
        if (millis() - druckBeginn >= langeDruckZeit) {
          gedruecktGemeldet = true;
          return true;
        }
      }
      return false;
    }
};

// Testprogramm
const int TASTER_PIN = 14;
const int X_PIN = 34;
const int Y_PIN = 35;
const unsigned long AUSGABE_INTERVALL = 500;

Joystick joystick(TASTER_PIN, X_PIN, Y_PIN);
unsigned long letzteAusgabe = 0;

void setup() {
  Serial.begin(9600);
  Serial.println("Joystick-Test gestartet");
}

void loop() {
  joystick.aktualisiere();

  if (joystick.wurdeGedrueckt()) {
    Serial.println("Taster wurde kurz gedrückt");
  }

  if (joystick.wurdeLangeGedrueckt()) {
    Serial.println("Taster wurde lange gedrückt");
  }

  unsigned long aktuelleZeit = millis();
  if (aktuelleZeit - letzteAusgabe >= AUSGABE_INTERVALL) {
    letzteAusgabe = aktuelleZeit;
    Serial.print("X: ");
    Serial.print(joystick.getX());
    Serial.print(" | Y: ");
    Serial.println(joystick.getY());
  }
} 
