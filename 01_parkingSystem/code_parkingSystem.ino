int trigger = 5;
int eco = 23;
int led_1 = 25;
int led_2 = 17;
int led_3 = 16;
int led_4 = 27;
int led_5 = 14;
long duration;
int distance;
#define buzzer 18

void setup() {
  pinMode(trigger, OUTPUT);
  pinMode(eco, INPUT);
  pinMode(led_1, OUTPUT);
  pinMode(led_2, OUTPUT);
  pinMode(led_3, OUTPUT);
  pinMode(led_4, OUTPUT);
  pinMode(led_5, OUTPUT);
  pinMode(buzzer, OUTPUT);
  Serial.begin(115200);
}

void loop() {
  // Disparo del trigger
  digitalWrite(trigger, LOW);
  delayMicroseconds(2);
  digitalWrite(trigger, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigger, LOW);

  // Leer duración del pulso
  duration = pulseIn(eco, HIGH, 30000);
  if(duration == 0){
    Serial.println("Sin eco");
    distance = 0;
  } else {
    distance = duration / 58.2;
    Serial.println(distance);
  }

  // Actualizar LEDs según distancia
  digitalWrite(led_1, distance < 50 && distance != 0);
  digitalWrite(led_2, distance < 40 && distance != 0);
  digitalWrite(led_3, distance < 30 && distance != 0);
  digitalWrite(led_4, distance < 20 && distance != 0);
  digitalWrite(led_5, distance < 10 && distance != 0);

  // Control del buzzer: cuanto más cerca, más rápido
  if(distance > 0 && distance < 50){
    // Definir intervalo de pitido proporcional a la distancia
    int delayTime;
    if(distance >= 40) delayTime = 1000; // pitido cada 1 s
    else if(distance >= 30) delayTime = 500; // pitido cada 0.5 s
    else if(distance >= 20) delayTime = 250; // pitido cada 0.25 s
    else if(distance >= 10) delayTime = 150; // pitido cada 0.15 s
    else delayTime = 75; // pitido muy rápido

    // Pitido breve
    digitalWrite(buzzer, HIGH);
    delay(50);
    digitalWrite(buzzer, LOW);
    delay(delayTime);
  } else {
    digitalWrite(buzzer, LOW); // apagar buzzer si está lejos
  }
}
