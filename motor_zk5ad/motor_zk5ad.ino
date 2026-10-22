// Arah motor:  1 = MAJU,  -1 = MUNDUR,  0 = BERHENTI
int arahMotorA = 1;
int arahMotorB = 1;

// Kecepatan motor: 0 (diam) sampai 255 (paling cepat)
int kecepatanMotorA = 150;
int kecepatanMotorB = 150;

// Alokasi pin
const int IN1 = 5;
const int IN2 = 6;
const int IN3 = 9;
const int IN4 = 10;

void setup() {
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
}

void loop() {
  jalankanMotor(IN1, IN2, arahMotorA, kecepatanMotorA);
  jalankanMotor(IN3, IN4, arahMotorB, kecepatanMotorB);
}

// Menggerakkan satu motor sesuai arah dan kecepatan
void jalankanMotor(int pinA, int pinB, int arah, int kecepatan) {
  kecepatan = constrain(kecepatan, 0, 255);

  if (arah == 1) {          // MAJU
    analogWrite(pinA, kecepatan);
    analogWrite(pinB, 0);
  } else if (arah == -1) {  // MUNDUR
    analogWrite(pinA, 0);
    analogWrite(pinB, kecepatan);
  } else {                  // BERHENTI
    analogWrite(pinA, 0);
    analogWrite(pinB, 0);
  }
}
