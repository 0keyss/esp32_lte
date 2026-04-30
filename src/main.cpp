#include <Arduino.h>

#define TINY_GSM_RX_BUFFER 1024
#define TINY_GSM_DEBUG Serial

#include <TinyGsmClient.h>
#include <WiFi.h>
#include <WebServer.h>

#define MODEM_TX     27
#define MODEM_RX     26
#define MODEM_PWRKEY 4
#define MODEM_FLIGHT 25
#define LED_PIN      12

const char apn[]      = "internet";
const char gprsUser[] = "";
const char gprsPass[] = "";
const char simPIN[]   = "";

const char* ap_ssid = "ESP32-LTE";
const char* ap_pass = "12345678";

HardwareSerial SerialAT(1);
TinyGsm modem(SerialAT);
WebServer server(80);

bool lteOk = false;
String localIp = "-";
String operName = "-";
int signalQ = -1;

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

bool connectLTE() {
    Serial.println("Initializing modem...");
    if (!modem.init()) {
        Serial.println("modem.init() failed");
        return false;
    }

    Serial.print("Modem info: ");
    Serial.println(modem.getModemInfo());

    if (strlen(simPIN) && modem.getSimStatus() != 3) {
        modem.simUnlock(simPIN);
    }

    Serial.println("Waiting for network...");
    if (!modem.waitForNetwork(120000L, true)) {
        Serial.println("waitForNetwork() failed");
        return false;
    }

    if (!modem.isNetworkConnected()) {
        Serial.println("Network not connected");
        return false;
    }

    operName = modem.getOperator();
    signalQ = modem.getSignalQuality();

    Serial.print("Operator: ");
    Serial.println(operName);

    Serial.print("Signal quality: ");
    Serial.println(signalQ);

    Serial.println("Connecting packet data...");
    if (!modem.gprsConnect(apn, gprsUser, gprsPass)) {
        Serial.println("gprsConnect() failed");
        return false;
    }

    if (!modem.isGprsConnected()) {
        Serial.println("Packet data not connected");
        return false;
    }

    localIp = modem.localIP().toString();

    Serial.print("Local IP: ");
    Serial.println(localIp);

    return true;
}

void startAP() {
    WiFi.mode(WIFI_AP);
    bool ok = WiFi.softAP(ap_ssid, ap_pass);

    Serial.print("softAP result: ");
    Serial.println(ok ? "OK" : "FAIL");

    Serial.print("AP IP: ");
    Serial.println(WiFi.softAPIP());
}

void handleRoot() {
    String html;
    html += "<!doctype html><html><head>";
    html += "<meta name='viewport' content='width=device-width,initial-scale=1'>";
    html += "<title>ESP32 LTE status</title>";
    html += "</head><body style='font-family:Arial,sans-serif;padding:20px'>";
    html += "<h1>ESP32 LTE status</h1>";
    html += "<p><b>AP SSID:</b> ";
    html += ap_ssid;
    html += "</p>";
    html += "<p><b>AP IP:</b> ";
    html += WiFi.softAPIP().toString();
    html += "</p>";
    html += "<p><b>LTE connected:</b> ";
    html += (lteOk ? "YES" : "NO");
    html += "</p>";
    html += "<p><b>Operator:</b> ";
    html += operName;
    html += "</p>";
    html += "<p><b>Signal quality:</b> ";
    html += String(signalQ);
    html += "</p>";
    html += "<p><b>LTE local IP:</b> ";
    html += localIp;
    html += "</p>";
    html += "<p>To jest test AP + LTE. Internet dla klientow Wi-Fi jeszcze nie jest routowany.</p>";
    html += "</body></html>";

    server.send(200, "text/html", html);
}

void setup() {
    Serial.begin(115200);
    delay(1500);
    Serial.println("\n\n=== SIM7600 + SoftAP test ===");

    SerialAT.begin(115200, SERIAL_8N1, MODEM_RX, MODEM_TX);
    delay(100);

    modemPowerOn();
    delay(5000);

    lteOk = connectLTE();

    startAP();

    server.on("/", handleRoot);
    server.begin();
    Serial.println("HTTP server started");
}

void loop() {
    modem.maintain();
    server.handleClient();

    static uint32_t last = 0;
    if (millis() - last > 10000) {
        last = millis();
        Serial.print("LTE: ");
        Serial.print(modem.isNetworkConnected() ? "NET-YES" : "NET-NO");
        Serial.print(" | DATA: ");
        Serial.print(modem.isGprsConnected() ? "YES" : "NO");
        Serial.print(" | AP clients: ");
        Serial.println(WiFi.softAPgetStationNum());
    }
}