#include <Arduino.h>

#define TINY_GSM_MODEM_SIM7600
#define TINY_GSM_RX_BUFFER 1024
#define TINY_GSM_DEBUG Serial

#include <TinyGsmClient.h>
#include <ArduinoHttpClient.h>

#define MODEM_TX     27
#define MODEM_RX     26
#define MODEM_PWRKEY 4
#define MODEM_FLIGHT 25
#define LED_PIN      12

const char apn[]      = "internet";   // zmien, jesli masz inny APN
const char gprsUser[] = "";
const char gprsPass[] = "";
const char simPIN[]   = "";

HardwareSerial SerialAT(1);
TinyGsm modem(SerialAT);
TinyGsmClient client(modem);
HttpClient http(client, "example.org", 80);

void modemPowerOn() {
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, HIGH);

    pinMode(MODEM_PWRKEY, OUTPUT);
    digitalWrite(MODEM_PWRKEY, HIGH);
    delay(300);
    digitalWrite(MODEM_PWRKEY, LOW);

    pinMode(MODEM_FLIGHT, OUTPUT);
    digitalWrite(MODEM_FLIGHT, HIGH);
}

void setup() {
    Serial.begin(115200);
    delay(1500);
    Serial.println("\n\n=== SIM7600 LTE HTTP test ===");

    SerialAT.begin(115200, SERIAL_8N1, MODEM_RX, MODEM_TX);
    delay(100);

    modemPowerOn();
    delay(5000);

    Serial.println("Initializing modem...");
    if (!modem.init()) {
        Serial.println("modem.init() failed");
        return;
    }

    Serial.print("Modem info: ");
    Serial.println(modem.getModemInfo());

    if (strlen(simPIN) && modem.getSimStatus() != 3) {
        modem.simUnlock(simPIN);
    }

    Serial.println("Waiting for network...");
    if (!modem.waitForNetwork(120000L, true)) {
        Serial.println("waitForNetwork() failed");
        return;
    }

    if (!modem.isNetworkConnected()) {
        Serial.println("Network not connected");
        return;
    }

    Serial.print("Operator: ");
    Serial.println(modem.getOperator());

    Serial.print("Signal quality: ");
    Serial.println(modem.getSignalQuality());

    Serial.println("Connecting packet data...");
    if (!modem.gprsConnect(apn, gprsUser, gprsPass)) {
        Serial.println("gprsConnect() failed");
        return;
    }

    if (!modem.isGprsConnected()) {
        Serial.println("Packet data not connected");
        return;
    }

    Serial.print("Local IP: ");
    Serial.println(modem.localIP());

    Serial.println("Sending HTTP GET...");
    int err = http.get("/");
    if (err != 0) {
        Serial.print("HTTP GET failed, err = ");
        Serial.println(err);
        return;
    }

    int status = http.responseStatusCode();
    Serial.print("HTTP status: ");
    Serial.println(status);

    String body = http.responseBody();
    Serial.println("Body:");
    Serial.println(body);

    http.stop();

    Serial.println("HTTP test finished");
}

void loop() {
    modem.maintain();

    static uint32_t last = 0;
    if (millis() - last > 10000) {
        last = millis();
        Serial.print("Network: ");
        Serial.print(modem.isNetworkConnected() ? "YES" : "NO");
        Serial.print(" | Data: ");
        Serial.println(modem.isGprsConnected() ? "YES" : "NO");
    }
}