// Minimaler Arduino-Ersatz fuer Host-Tests (nur was Joystick.h braucht).
// Die Funktionen implementiert der jeweilige Test selbst (simulierte Pins und Zeit).
#ifndef ARDUINO_STUB_H
#define ARDUINO_STUB_H

#define INPUT 0x01
#define INPUT_PULLUP 0x05
#define LOW 0
#define HIGH 1

void pinMode(int pin, int modus);
int digitalRead(int pin);
int analogRead(int pin);
unsigned long millis();

#endif
