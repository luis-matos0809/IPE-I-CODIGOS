/*
 * Catapulta CG5 - Versão Arduino com Motor de Passo
 *
 * Hardware necessário:
 *  - Arduino Uno/Mega
 *  - Motor de passo (28BYJ-48 ou NEMA 17)
 *  - Driver: ULN2003 (para 28BYJ-48) ou A4988/DRV8825 (para NEMA 17)
 *  - Módulo Bluetooth HC-05 ou HC-06
 *  - 3 LEDs com resistores (~220Ω)
 *
 * Comunicação Bluetooth:
 *  - HC-05/HC-06 TX → Arduino pino RX (0) [ou SoftwareSerial]
 *  - HC-05/HC-06 RX → Arduino pino TX (1) via divisor de tensão
 *
 * ATENÇÃO: Durante o upload, desconecte o HC-05 dos pinos 0 e 1,
 *          pois eles compartilham o Serial USB.
 *          Recomenda-se usar SoftwareSerial nos pinos 10 e 11.
 *
 * Configuração de passos (28BYJ-48 com ULN2003):
 *  - 2048 passos = 1 volta completa (modo meia-passo)
 *  - Ajuste STEPS_POR_GRAU conforme seu motor e mecânica
 */

#include <Stepper.h>
#include <SoftwareSerial.h>

// ─── Configuração do Motor de Passo ───────────────────────────────────────────
// Para 28BYJ-48 com ULN2003: 2048 passos/volta em meia-passo
// Para NEMA 17 com A4988: ajuste para 200 passos/volta (1.8°/passo)
#define STEPS_PER_REV     2048      // Passos por revolução completa
#define MOTOR_RPM         10        // Velocidade do motor (RPM)

// Pinos do driver ULN2003 (IN1, IN2, IN3, IN4)
// Para A4988: use apenas 2 pinos (STEP e DIR) — ver comentário abaixo
#define MOTOR_PIN1        8
#define MOTOR_PIN2        9
#define MOTOR_PIN3        10
#define MOTOR_PIN4        11

// Passos por grau (ajuste conforme a redução mecânica da sua catapulta)
// Exemplo: se 1 grau de braço = 5.68 passos do motor (2048 / 360)
#define STEPS_POR_GRAU    (STEPS_PER_REV / 360.0)

// ─── Pinos dos LEDs ───────────────────────────────────────────────────────────
#define LED1              2
#define LED2              3
#define LED3              4

// ─── Bluetooth (SoftwareSerial) ───────────────────────────────────────────────
// Use pinos diferentes de 0 e 1 para não conflitar com Serial USB
#define BT_RX             6   // Arduino recebe (conectar no TX do HC-05)
#define BT_TX             7   // Arduino transmite (conectar no RX do HC-05)

// ─── Objetos ──────────────────────────────────────────────────────────────────
Stepper motor(STEPS_PER_REV, MOTOR_PIN1, MOTOR_PIN3, MOTOR_PIN2, MOTOR_PIN4);
//                                         ^ordem correta para 28BYJ-48

SoftwareSerial SerialBT(BT_RX, BT_TX);

// ─── Variáveis de controle ────────────────────────────────────────────────────
int posicaoAtual = 0;   // Rastreia posição atual em passos (para retornar ao zero)

void setup() {
  Serial.begin(9600);
  SerialBT.begin(9600);   // HC-05/HC-06 padrão: 9600 baud

  pinMode(LED1, OUTPUT);
  pinMode(LED2, OUTPUT);
  pinMode(LED3, OUTPUT);

  motor.setSpeed(MOTOR_RPM);

  // Garante LEDs apagados no início
  digitalWrite(LED1, LOW);
  digitalWrite(LED2, LOW);
  digitalWrite(LED3, LOW);

  SerialBT.println("Catapulta pronta. Digite a distancia (1-4):");
  Serial.println("Catapulta pronta.");
}

void loop() {
  if (SerialBT.available()) {
    int distancia = SerialBT.parseInt();

    // Limpa buffer residual
    while (SerialBT.available()) SerialBT.read();

    // Mapeia distância → ângulo (ajuste os ângulos conforme sua mecânica)
    int angulo = 0;
    switch (distancia) {
      case 1: angulo = 10; break;
      case 2: angulo = 20; break;
      case 3: angulo = 30; break;
      case 4: angulo = 40; break;
      default:
        SerialBT.println("Distancia invalida. Use 1, 2, 3 ou 4.");
        return;
    }

    // Converte ângulo em passos
    int passos = (int)(angulo * STEPS_POR_GRAU);

    SerialBT.print("Distancia: ");
    SerialBT.print(distancia);
    SerialBT.print(" -> Angulo: ");
    SerialBT.print(angulo);
    SerialBT.print(" graus -> Passos: ");
    SerialBT.println(passos);

    // ── Fase 1: Tensionar a catapulta (mover para posição de disparo) ──
    digitalWrite(LED1, HIGH);
    motor.step(passos);         // Gira motor no sentido horário
    posicaoAtual = passos;
    delay(500);

    // ── Fase 2: Preparar disparo ──
    digitalWrite(LED2, HIGH);
    delay(200);

    // ── Fase 3: Disparar (giro rápido completo — simula lançamento) ──
    // Gira de forma mais rápida para simular o disparo
    int rpmOriginal = MOTOR_RPM;
    motor.setSpeed(MOTOR_RPM * 3);    // Aumenta velocidade no disparo
    motor.step(STEPS_PER_REV / 2);   // Meia-volta de disparo
    posicaoAtual += STEPS_PER_REV / 2;
    motor.setSpeed(rpmOriginal);      // Restaura velocidade
    delay(300);

    // ── Fase 4: Retornar à posição inicial ──
    digitalWrite(LED3, HIGH);
    delay(200);

    motor.step(-posicaoAtual);        // Retorna ao zero (sentido anti-horário)
    posicaoAtual = 0;
    delay(500);

    // ── Apaga LEDs ──
    digitalWrite(LED1, LOW);
    digitalWrite(LED2, LOW);
    digitalWrite(LED3, LOW);

    SerialBT.println("Pronto. Digite a proxima distancia:");
    Serial.println("Ciclo concluido.");
  }

  delay(10);
}

/*
 * ─── NOTAS PARA DRIVER A4988 / DRV8825 (NEMA 17) ────────────────────────────
 *
 * Se usar A4988 em vez de ULN2003, substitua o controle do motor por:
 *
 * #define STEP_PIN  9
 * #define DIR_PIN   8
 * #define STEPS_PER_REV 200  // NEMA 17 padrão (1.8°/passo)
 *
 * void moverMotor(int passos) {
 *   digitalWrite(DIR_PIN, passos > 0 ? HIGH : LOW);
 *   passos = abs(passos);
 *   for (int i = 0; i < passos; i++) {
 *     digitalWrite(STEP_PIN, HIGH);
 *     delayMicroseconds(1000);   // Ajuste a velocidade aqui (menor = mais rápido)
 *     digitalWrite(STEP_PIN, LOW);
 *     delayMicroseconds(1000);
 *   }
 * }
 *
 * E substitua todas as chamadas motor.step(x) por moverMotor(x).
 * ─────────────────────────────────────────────────────────────────────────────
 */
