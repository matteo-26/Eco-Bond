#include <WiFi.h>
#include <HTTPClient.h>

// Connessione
const char* ssid = "WebCube-9FF4";
const char* password = "4X7VVJZ5";
//IP
const char* serverName = "http://192.168.1.175:5000/api/consumo"; 

// --- IMPOSTAZIONI SENSORE ACQUA ---
const int sensorPin = 15; // Pin sensore
volatile long conteggioImpulsi = 0; // Totale assoluto degli impulsi
float litriTotali = 0.0;
float portata = 0.0; // Velocità dell'acqua in L/min

// Variabile per ricordare quanti impulsi avevamo 2 secondi fa
long impulsiPrecedenti = 0; 

// La funzione "Interrupt" che scatta ogni volta che la rotellina fa un giro
void IRAM_ATTR contaImpulso() {
  conteggioImpulsi++;
}

// Timer per spedire i dati ogni 2 secondi
unsigned long ultimoInvio = 0;
const unsigned long attesaInvio = 2000;

void setup() {
  Serial.begin(115200);

  // 1. Setup del Sensore
  pinMode(sensorPin, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(sensorPin), contaImpulso, FALLING);

  // 2. Setup del Wi-Fi
  Serial.print("Connessione al Wi-Fi: ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  
  while(WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✅ Connesso al Wi-Fi!");
  Serial.print("Indirizzo IP dell'ESP32: ");
  Serial.println(WiFi.localIP());
}

void loop() {
  // Mettiamo "in pausa" gli interrupt per un millisecondo per leggere il valore senza errori
  noInterrupts();
  long impulsiAttuali = conteggioImpulsi;
  interrupts();
  
  // 1. CALCOLO DEI LITRI TOTALI (Cumulativo)
  litriTotali = impulsiAttuali / 450.0;

  // 2. STAMPA E SPEDIZIONE (Ogni 2 secondi)
  if ((millis() - ultimoInvio) > attesaInvio) {
    
    // --- CALCOLO DELLA PORTATA (L/min) ---
    // Quanti impulsi sono avvenuti negli ultimi 2 secondi?
    long impulsiFattiOra = impulsiAttuali - impulsiPrecedenti;
    impulsiPrecedenti = impulsiAttuali; // Aggiorniamo la memoria per il prossimo giro
    
    // Litri passati in 2 secondi = impulsiFattiOra / 450.0
    // Moltiplichiamo per 30 per ottenere i litri in 60 secondi (1 minuto)
    portata = (impulsiFattiOra / 450.0) * 30.0;
    // -------------------------------------

    // Mostriamo i dati nel Monitor Seriale
    Serial.print("💧 Totale: ");
    Serial.print(litriTotali, 2);
    Serial.print(" L | 🌊 Portata: ");
    Serial.print(portata, 2);
    Serial.println(" L/min");

    // Spediamo al server Node.js
    if(WiFi.status() == WL_CONNECTED){
      HTTPClient http;
      http.begin(serverName);
      http.addHeader("Content-Type", "application/json"); 
      
      // JSON aggiornato con entrambi i dati
      String jsonPayload = "{\"litri\": " + String(litriTotali, 2) + ", \"portata\": " + String(portata, 2) + "}";
      
      int httpResponseCode = http.POST(jsonPayload);
      
      if(httpResponseCode > 0) {
        Serial.print("✅ Inviato al server. Codice: ");
        Serial.println(httpResponseCode);
      } else {
        Serial.print("❌ Errore di invio. Codice: ");
        Serial.println(httpResponseCode);
      }
      http.end(); 
    }
    
    ultimoInvio = millis();
  }
}
