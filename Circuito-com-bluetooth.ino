#include "BluetoothSerial.h"
#include <AccelStepper.h>
#include <math.h>

#define STEP_DISTANCIA 1

BluetoothSerial SerialBT;

// Pinos do ULN2003
#define IN1 16
#define IN2 17
#define IN3 18
#define IN4 19

#define led1 25
#define led2 26
#define led3 27

// 28BYJ-48 com ULN2003
AccelStepper motor(AccelStepper::HALF4WIRE, IN1, IN3, IN2, IN4);

// Geralmente 2048 passos = 360 graus
#define PASSOS_POR_VOLTA 2048

long anguloParaPassos(float angulo) {
  return (long)(angulo * PASSOS_POR_VOLTA / 360.0);
}

void setup() {
  Serial.begin(9600);
  SerialBT.begin("Catapulta CG5");

  pinMode(led1, OUTPUT);
  pinMode(led2, OUTPUT);
  pinMode(led3, OUTPUT);

  motor.setMaxSpeed(600);
  motor.setAcceleration(300);

  motor.setCurrentPosition(0);

  SerialBT.println("Catapulta pronta. Digite a distancia (1-4):");
}

void loop() {
  if (SerialBT.available()) {
    int distancia = SerialBT.parseInt();
    while (SerialBT.available()) SerialBT.read();

    distancia = STEP_DISTANCIA * floor(distancia / STEP_DISTANCIA);

    int ang = 0;

    switch (distancia) {
      case 1: ang = 10; break;
      case 2: ang = 20; break;
      case 3: ang = 30; break;
      case 4: ang = 40; break;
      default:
        SerialBT.println("Distancia invalida. Use 1, 2, 3 ou 4.");
        return;
    }

    long passos = anguloParaPassos(ang);

    SerialBT.print("Distancia: ");
    SerialBT.print(distancia);
    SerialBT.print(" cm -> Angulo: ");
    SerialBT.print(ang);
    SerialBT.print(" graus -> Passos: ");
    SerialBT.println(passos);

    digitalWrite(led1, HIGH);

    motor.moveTo(passos);
    while (motor.distanceToGo() != 0) {
      motor.run();
    }

    delay(500);

    digitalWrite(led2, HIGH);
    delay(200);

    // Aqui seria o momento do disparo da catapulta
    digitalWrite(led3, HIGH);
    delay(500);

    // Retorna para a posição inicial
    motor.moveTo(0);
    while (motor.distanceToGo() != 0) {
      motor.run();
    }

    digitalWrite(led1, LOW);
    digitalWrite(led2, LOW);
    digitalWrite(led3, LOW);

    SerialBT.println("Pronto. Digite a proxima distancia:");
  }
}
