#include <DHT.h>
#include <esp_wifi.h>
#include <ArduinoWebsockets.h>
#include "env.h"
#include "../src/TFT_eSPI/TFT_eSPI.h"

#define DHT_GPIO 27
#define YL69_GPIO 35
#define DHT_TYPE DHT11
#define DISPLAY_GPIO 21

DHT dht(DHT_GPIO, DHT_TYPE);
TFT_eSPI tft = TFT_eSPI();

#include <Arduino.h>
#include <WiFi.h>

websockets::WebsocketsClient client;

void displayReadings(){
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();
  int moisture = analogRead(YL69_GPIO);

  tft.setTextSize(2);
  tft.drawString("Temperature: ", 10, 75, 1);
  tft.drawString("Humidity: ", 10, 140, 1);
  tft.drawString("Moisture: ", 10, 195, 1);
 
  tft.setTextColor(TFT_YELLOW);
  tft.setTextSize(1);
  tft.drawString(String(temperature), 155, 55, 6);
  tft.drawString(String(humidity), 155, 120, 6);
  tft.drawString(String(moisture), 155, 185, 6);
  tft.drawChar('C', 280, 75, 4);
  tft.drawChar('%', 280, 135, 4);
  tft.drawChar('%', 280, 195, 4);

  tft.setTextColor(TFT_WHITE);
}

void displayWiFiStatus(){
  tft.drawString("WiFi Status ", 10, 10, 2);
  if(!WiFi.isConnected()){
    tft.fillCircle(100, 20, 12, TFT_RED);
  }
  else{
    tft.fillCircle(100, 20, 12, TFT_GREEN);
  }
}

void displayServerStatus(){
  tft.drawString("Server Status ", 160, 10, 2);
  if(!client.available()){
    tft.fillCircle(280, 20, 12, TFT_RED);
  }
  else{
     tft.fillCircle(280, 20, 12, TFT_GREEN);
  }
}

void refreshScreen(){
  tft.fillScreen(TFT_BLACK);
  displayWiFiStatus();
  displayServerStatus();
  displayReadings();
}

void setup() {
  Serial.begin(115200);
  dht.begin();
  pinMode(YL69_GPIO, INPUT);
  WiFi.begin(ssid, password);
  Serial.print("MAC Address: ");
  Serial.println(WiFi.macAddress());
  
  pinMode(DISPLAY_GPIO, OUTPUT);
  digitalWrite(21, HIGH);
  tft.init();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  
  displayWiFiStatus();
  displayServerStatus();
  while(!client.available()){
    if(!WiFi.isConnected()){
      displayReadings();
      WiFi.begin(ssid, password);
      delay(15000);
    }
    else{
      client.connect(ws_server_url);
    }
    
    Serial.print("WiFi Status: " + WiFi.isConnected());
    refreshScreen();
      
    delay(5000);
  }
  displayWiFiStatus();
  displayServerStatus();
}

void loop() {
  client.poll();
  displayReadings();

  Serial.print("WiFi Status: " + WiFi.isConnected());

  while(!WiFi.isConnected()){
    WiFi.begin(ssid, password);
    displayReadings();
    delay(10000);
  }

  displayWiFiStatus();
  displayServerStatus();
  if(client.available()){
    int rawMoisture = analogRead(YL69_GPIO);
    int moisturePercent = map(rawMoisture, 0, 4095, 100, 0);
    
    String dataJson = "{\"temp\": \"" + String(dht.readTemperature()) + "\", \"humidity\": \"" + String(dht.readHumidity()) + "\", \"groundMoisture\": \"" + moisturePercent + "\"}";
    Serial.print(dataJson);
    client.send(dataJson);
  }
  else{
    client.connect(ws_server_url);
  }

  refreshScreen();
  delay(10000);
}
