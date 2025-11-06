#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "DHT.h"
#include <Adafruit_Sensor.h>	// incluye librerias para sensor BMP280
#include <Adafruit_BMP280.h>
#include <TinyGPS++.h> // Librería para procesar datos del GPS
#include <WiFi.h>
#include "ThingSpeak.h"

#define BTN_ENTER  36
#define BTN_BACK   39
#define BTN_UP     34
#define BTN_DOWN   35
#define pin2 32
#define SENSOR_PIN 33  // Pin del sensor IR
#define RXD2 16
#define TXD2 17

float TEMPERATURA;		// variable para almacenar valor de temperatura
float PRESION, P0;

volatile unsigned int vueltas = 0;  // contador de vueltas
unsigned long tiempoAnterior = 0;
const unsigned long intervalo = 1000; // medir cada 5 segundos
const float diametro = 0.01; // en metros (ejemplo: 10 cm)
const float circunferencia = 3.1416 * diametro;
void IRAM_ATTR contarVuelta() {
  vueltas++;
}

int networkCount = 0;
int selectedNetwork = 0;
String ssidList[20];
String selectedSSID = "";
String password = "";
int charIndex = 0;
char currentChar = 'A';
bool enterHeld = false;

bool conectado = false;

unsigned long channelID = 3116734;                //ID de vuestro canal.
const char* WriteAPIKey = "VFF136ZOO4L7GAHJ";     //Write API Key de vuestro canal.

WiFiClient cliente;

HardwareSerial neogps(1); // Se define un puerto serie adicional para el GPS
char datoCmd = 0; // Variable para almacenar datos recibidos del GPS
#define NMEA 0 // Modo de operación (0 = datos procesados por TinyGPS++, 1 = datos en bruto)
#define I2C_ADDR 0x27  // Dirección I2C del LCD
TinyGPSPlus gps; // Creación del objeto GPS

LiquidCrystal_I2C lcd (0x27, 2, 1, 0, 4, 5, 6, 7);
DHT dht2(pin2, DHT22); 
Adafruit_BMP280 bmp;

enum menu {
  temperatura,
  enviar_datos,
  GPS,
  latlong,
  diahora,
  velysat,
  altitud,
  precion,
  viento,
  wifi,
  SCAN,
  SELECT_SSID,
  ENTER_PASSWORD,
  CONNECTING,
  CONNECTED,
  FAILED
} menu = temperatura;

void setup() {
 Serial.begin(115200);
    lcd.setBacklightPin(3,POSITIVE);	// puerto P3 de PCF8574 como positivo
    lcd.setBacklight(HIGH);		// habilita iluminacion posterior de LCD
    lcd.begin(16, 2);			// 16 columnas por 2 lineas para LCD 1602A
    lcd.clear();	

  pinMode(BTN_ENTER, INPUT_PULLUP);
  pinMode(BTN_BACK, INPUT_PULLUP);
  pinMode(BTN_UP, INPUT_PULLUP);
  pinMode(BTN_DOWN, INPUT_PULLUP);
  dht2.begin();
  pinMode(SENSOR_PIN, INPUT_PULLUP);

  attachInterrupt(digitalPinToInterrupt(SENSOR_PIN), contarVuelta, FALLING);

  if ( !bmp.begin() ) {				// si falla la comunicacion con el sensor mostrar
    Serial.println("BMP280 no encontrado !");	// texto y detener flujo del programa
    while (1);					// mediante bucle infinito
  }

 neogps.begin(9600, SERIAL_8N1, RXD2, TXD2); // Configurar comunicación con el GPS
  
 ThingSpeak.begin(cliente);
  
}

void loop() {
 switch (menu) {
    case temperatura:
      temp();
      break;
    case enviar_datos:
      enviar_datos1();
      break;
    case GPS:
      gps1();
      break;
    case precion:
      precion1();
      break;
    case viento:
      viento1();
      break;
    case wifi:
      wifi1();
      break;
    case latlong:
      latlong1();
      break;
    case diahora:
      diahora1();
      break;
    case velysat:
      velysat1();
      break;
    case altitud:
      altitud1();
      break;
    case SELECT_SSID:
      handleSSIDSelection();
      break;
    case ENTER_PASSWORD:
      handlePasswordInput();
      break;
    case CONNECTING:
      connectToWiFi();
      break;
    case CONNECTED:
      lcd.setCursor(0, 1);
      lcd.print("Conectado!");
      conectado = true; 
      break;
    case FAILED:
      lcd.setCursor(0, 1);
      lcd.print("Error conexion");
      break;
    default:
      break;
  }

}


/*
if (sepreciono(BTN_ENTER)){
  Serial.println("enter");
}

if (sepreciono(BTN_BACK)){
  Serial.println("back");
}

if (sepreciono(BTN_UP)){
  Serial.println("up");
}

if (sepreciono(BTN_DOWN)){
  Serial.println("down");
}
*/
void temp(){
  delay(200);
  float t2 = dht2.readTemperature();
  float h2 = dht2.readHumidity();

  while (isnan(t2) || isnan(h2)){
    Serial.println("Lectura fallida en el sensor DHT22, repitiendo lectura...");
    delay(2000);
    t2 = dht2.readTemperature();
    h2 = dht2.readHumidity();
  }
  lcd.setCursor(0, 0);
  lcd.print("temp: ");
  lcd.print(t2);
  Serial.println(" ºC.");
  lcd.setCursor(0, 1);
  lcd.print("hum: ");
  lcd.print(h2);
  Serial.println(" %."); 
  /////////////////////////////////////////////
  Serial.print("Temperatura DHT22: ");
  Serial.print(t2);
  Serial.println(" ºC.");
  Serial.print("Humedad DHT22: ");
  Serial.print(h2);
  Serial.println(" %."); 
  Serial.println("-----------------------");


 if (sepreciono(BTN_UP)){
   Serial.println("up");
   menu = enviar_datos;
   lcd.clear();
   delay(200);
 }

 if (sepreciono(BTN_DOWN)){
  Serial.println("down");
  menu = wifi;
  lcd.clear();
  delay(200);
 }
}
void enviar_datos1(){

  lcd.setCursor(0, 0);
  lcd.print("enviar datos");
  if(conectado == false){
    lcd.clear();
    lcd.setCursor(0,1);
    lcd.print("conectado");
    if (sepreciono(BTN_ENTER)){
      Serial.println("enter");
      lcd.clear();
      lcd.setCursor(0,0);
      lcd.print("enviando datos");
     enviar_datos2();
    }
  }
   else{
    lcd.clear();
    lcd.setCursor(0, 1);
    lcd.print("no conectado");
  }
  


  if (sepreciono(BTN_UP)){
   Serial.println("up");
   menu = GPS;
   lcd.clear();
   delay(200);
 }
 if (sepreciono(BTN_DOWN)){
  Serial.println("down");
  menu = temperatura;
  lcd.clear();
  delay(200);
 }
}
void gps1(){
  
  if (NMEA) // Si el modo NMEA está activado, mostrar datos en bruto del GPS
  {
    while (neogps.available()) // Mientras haya datos disponibles en el GPS
    {
      datoCmd = (char)neogps.read(); // Leer un byte de datos
      Serial.print(datoCmd); // Enviar el dato leído al monitor serie
    }
  } 
  else // Si no, procesar los datos con TinyGPS++
  {
    boolean newData = false;
    for (unsigned long start = millis(); millis() - start < 1000;) // Esperar datos del GPS por 1 segundo
    {
      while (neogps.available()) // Mientras haya datos disponibles en el GPS
      {
        if (gps.encode(neogps.read())) // Procesar los datos entrantes
        {
          newData = true; // Indicar que se han recibido nuevos datos
        }
      }
    }  

    if(newData) // Si se recibieron nuevos datos
    {
      newData = false;
      Serial.println(gps.satellites.value()); // Mostrar el número de satélites en el monitor serie
      
    }
  }
  lcd.setCursor(7,0);
  lcd.print("GPS");
  if (sepreciono(BTN_ENTER)){
  Serial.println("enter");
  menu=latlong;
  lcd.clear();
 }
  if (sepreciono(BTN_UP)){
   Serial.println("up");
   menu = precion;
   lcd.clear();
   delay(200);
 }
 if (sepreciono(BTN_DOWN)){
  Serial.println("down");
  menu = enviar_datos;
  lcd.clear();
  delay(200);
 }
}
void precion1(){
  
  TEMPERATURA = bmp.readTemperature();		// almacena en variable el valor de temperatura
  PRESION = bmp.readPressure()/100;		// almacena en variable el valor de presion divido
						// por 100 para covertirlo a hectopascales
  lcd.setCursor(0, 0);
  lcd.print("Pres: ");			// muestra texto
  lcd.print(PRESION);			// muestra valor de la variable
  lcd.println(" hPa");			// muestra texto hPa indicando hectopascales

  lcd.setCursor(0, 1);
  lcd.print("ALTaprx:");		// muestra texto
  lcd.print(bmp.readAltitude());		// muestra valor de altitud con referencia a P0
  lcd.println(" m");				// muestra letra m indicando metros
  delay(500);					// demora de 5 segundos entre lecturas

  if (sepreciono(BTN_UP)){
   Serial.println("up");
   menu = viento;
   lcd.clear();
   delay(200);
 }
 if (sepreciono(BTN_DOWN)){
  Serial.println("down");
  menu = GPS;
  lcd.clear();
  delay(200);
 }
}

void viento1(){
  unsigned long tiempoActual = millis();
  
  if (tiempoActual - tiempoAnterior >= intervalo) {
    detachInterrupt(digitalPinToInterrupt(SENSOR_PIN));  // prevenir conteo mientras calculamos

    float rpm = (vueltas * 60.0) / (intervalo / 1000.0); // vueltas por minuto
    float velocidad = (rpm * circunferencia * 60.0) / 1000.0; // km/h

    Serial.print("RPM: ");
    Serial.print(rpm);
    Serial.print(" - Velocidad: ");
    Serial.print(velocidad);
    Serial.println(" km/h");

    lcd.setCursor(0, 0);
    lcd.print("Velocidad:");
    lcd.setCursor(0, 1);
    lcd.print(velocidad, 2);
    lcd.print(" km/h     ");

    vueltas = 0;
    tiempoAnterior = tiempoActual;

    attachInterrupt(digitalPinToInterrupt(SENSOR_PIN), contarVuelta, FALLING);
  }  



  if (sepreciono(BTN_UP)){
   Serial.println("up");
   menu = wifi;
   lcd.clear();
   delay(200);
 }
 if (sepreciono(BTN_DOWN)){
  Serial.println("down");
  menu = precion;
  lcd.clear();
  delay(200);
 }
}
void wifi1(){
  lcd.setCursor(0, 0);
  lcd.print("WIFI");
  lcd.setCursor(0, 1);
  lcd.print("Escaneando...");
  

  if (sepreciono(BTN_ENTER)){
  Serial.println("enter");
  menu = SELECT_SSID;
  scanNetworks();
  showSSID();
 }
  if (sepreciono(BTN_UP)){
   Serial.println("up");
   menu = temperatura;
   lcd.clear();
   delay(200);
 }
 if (sepreciono(BTN_DOWN)){
  Serial.println("down");
  menu = viento;
  lcd.clear();
  delay(200);
 }
}

//-------------------------------------------------------------------------------------------
 void latlong1(){
  lcd.setCursor(0, 0);
  lcd.print("LAT: ");
  lcd.print(gps.location.lat(),6);
  lcd.setCursor(0, 1);
  lcd.print("LON: "); 
  lcd.print(gps.location.lng(),6);  
  delay(200);

  if (sepreciono(BTN_BACK)){
  Serial.println("back");
  menu=GPS;
  lcd.clear();
  }
  if (sepreciono(BTN_DOWN)){
  Serial.println("down");
  menu=diahora;
  lcd.clear();
 }
 if (sepreciono(BTN_UP)){
  Serial.println("up");
  menu=altitud;
  lcd.clear();
 }
 
 }

 void diahora1(){
  lcd.setCursor(0, 0);
  lcd.print("HOR: "); 
  lcd.print(gps.time.hour());
  lcd.print(":");
  lcd.print(gps.time.minute());
  lcd.print(":");
  lcd.print(gps.time.second());
  lcd.setCursor(0, 1);
  lcd.print("FEC: "); 
  lcd.print(gps.date.day());
  lcd.print("/");
  lcd.print(gps.date.month());
  lcd.print("/");
  lcd.print(gps.date.year()); 
  delay(200);
 
  if (sepreciono(BTN_BACK)){
  Serial.println("back");
  menu=GPS;
  lcd.clear();
  }
  if (sepreciono(BTN_DOWN)){
  Serial.println("down");
  menu=velysat;
  lcd.clear();
 }
 if (sepreciono(BTN_UP)){
  Serial.println("up");
  menu=latlong;
  lcd.clear();
 }

 }
 void velysat1(){
  lcd.setCursor(0, 0);
  lcd.print("VEL: ");
  lcd.print(gps.speed.kmph());
  lcd.print("Km/h");
  lcd.setCursor(0, 1);
  lcd.print("SAT: "); 
  lcd.print(gps.satellites.value());
  delay(200);

  if (sepreciono(BTN_BACK)){
  Serial.println("back");
  menu=GPS;
  lcd.clear();
  }
  if (sepreciono(BTN_DOWN)){
  Serial.println("down");
  menu=altitud;
  lcd.clear();
 }
 if (sepreciono(BTN_UP)){
  Serial.println("up");
  menu=diahora;
  lcd.clear();
 }
 }
 void altitud1(){
  lcd.setCursor(0, 0);
  lcd.print("ALT: ");
  lcd.print(gps.altitude.meters(), 0); 
  delay(200);

  if (sepreciono(BTN_BACK)){
  Serial.println("back");
  menu=GPS;
  lcd.clear();
  }
  if (sepreciono(BTN_DOWN)){
  Serial.println("down");
  menu=latlong;
  lcd.clear();
 }
 if (sepreciono(BTN_UP)){
  Serial.println("up");
  menu=velysat;
  lcd.clear();
 }
 }
//-------------------------------------------------------------------------------------------


//-----------------------------------------------------------------------------------------------
 void scanNetworks() {
  networkCount = WiFi.scanNetworks();
  for (int i = 0; i < networkCount && i < 20; i++) {
    ssidList[i] = WiFi.SSID(i);
  }
 }

 void showSSID() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Red:");
  lcd.setCursor(0, 1);
  lcd.print(ssidList[selectedNetwork]);
 }

 void handleSSIDSelection() {
  if (sepreciono(BTN_UP)) {
    selectedNetwork = (selectedNetwork - 1 + networkCount) % networkCount;
    showSSID();
    delay(200);
  }

  if (sepreciono(BTN_DOWN)) {
    selectedNetwork = (selectedNetwork + 1) % networkCount;
    showSSID();
    delay(200);
  }

  if (sepreciono(BTN_ENTER)) {
    selectedSSID = ssidList[selectedNetwork];
    password = "";
    charIndex = 0;
    currentChar = 'A';
    lcd.clear();
    lcd.print("Pass:");
    lcd.setCursor(0, 1);
    lcd.print(currentChar);
    menu = ENTER_PASSWORD;
    delay(200);
  }
  if (sepreciono(BTN_BACK)){
  Serial.println("back");
  menu=wifi;
  lcd.clear();
  }
 }

 const char charSet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!@#$%&*-_.";
 int charSetSize = sizeof(charSet) - 1;

 void handlePasswordInput() {
  // Mostrar letra actual
  lcd.setCursor(0, 0);
  lcd.print("Letra: ");
  lcd.print(charSet[charIndex]);
  lcd.print("   "); // Limpieza

  // Mostrar contraseña en línea 2
  lcd.setCursor(0, 1);
  int len = password.length();
  if (len <= 16) {
    lcd.print(password);
    for (int i = len; i < 16; i++) lcd.print(" ");
  } else {
    lcd.print(password.substring(len - 16)); // Mostrar últimos 16
  }

  // Cambiar carácter
  if (sepreciono(BTN_UP)) {
    charIndex = (charIndex + 1) % charSetSize;
    delay(150);
  }

  if (sepreciono(BTN_DOWN)) {
    charIndex = (charIndex - 1 + charSetSize) % charSetSize;
    delay(150);
  }

  // Agregar carácter solo si el botón fue presionado y soltado
  if (digitalRead(BTN_ENTER) == HIGH && !enterHeld) {
    password += charSet[charIndex];
    enterHeld = true;
    delay(200);
  }

  // Cuando se suelta el botón ENTER
  if (digitalRead(BTN_ENTER) == LOW && enterHeld) {
    enterHeld = false;
  }

  // Mantener ENTER para conectar (más de 1 segundo)
  static unsigned long holdStart = 0;
  if (digitalRead(BTN_DOWN)&&digitalRead(BTN_UP) == HIGH) {
    if (holdStart == 0) holdStart = millis();
    if (millis() - holdStart > 1000) {
      menu = CONNECTING;
      holdStart = 0;
    }
  } else {
    holdStart = 0;
  }

  // Borrar o volver
  if (sepreciono(BTN_BACK)) {
    if (password.length() > 0) {
      password.remove(password.length() - 1);
    } else {
      menu = SELECT_SSID;
      showSSID();
    }
    delay(200);
  }
 }



 void connectToWiFi() {
  lcd.clear();
  lcd.print("Conectando...");
  Serial.println("Conectando a:");
  Serial.println(selectedSSID);
  Serial.println("Con clave:");
  Serial.println(password);  // <<< Esto muestra la contraseña real

  WiFi.begin(selectedSSID.c_str(), password.c_str());

  unsigned long startAttempt = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 10000) {
    delay(500);
  }

  if (WiFi.status() == WL_CONNECTED) {
    lcd.clear();
    lcd.print("Conectado a:");
    lcd.setCursor(0, 1);
    lcd.print(selectedSSID);
    menu = CONNECTED;
  } else {
    lcd.clear();
    lcd.print("Fallo conexion");
    menu = FAILED;
  }

  delay(2000);
  menu = SELECT_SSID;
  showSSID();
 }
//-----------------------------------------------------------------------------------------------

//-----------------------------------------------------------------------------------------------
 void enviar_datos2(){
 ThingSpeak.writeFields(channelID,WriteAPIKey);
 ThingSpeak.setField(1,dht2.readTemperature());
 ThingSpeak.setField(2,dht2.readHumidity());
 //----------------------------------------
 if (NMEA) // Si el modo NMEA está activado, mostrar datos en bruto del GPS
  {
    while (neogps.available()) // Mientras haya datos disponibles en el GPS
    {
      datoCmd = (char)neogps.read(); // Leer un byte de datos
      Serial.print(datoCmd); // Enviar el dato leído al monitor serie
    }
  } 
  else // Si no, procesar los datos con TinyGPS++
  {
    boolean newData = false;
    for (unsigned long start = millis(); millis() - start < 1000;) // Esperar datos del GPS por 1 segundo
    {
      while (neogps.available()) // Mientras haya datos disponibles en el GPS
      {
        if (gps.encode(neogps.read())) // Procesar los datos entrantes
        {
          newData = true; // Indicar que se han recibido nuevos datos
        }
      }
    }  

    if(newData) // Si se recibieron nuevos datos
    {
      newData = false;
      Serial.println(gps.satellites.value()); // Mostrar el número de satélites en el monitor serie
      
    }
  }
 ThingSpeak.setField(3,(float)gps.location.lat());
 ThingSpeak.setField(4,(float)gps.location.lng());
 ThingSpeak.setField(6,bmp.readPressure()/100);
 ThingSpeak.setField(7,bmp.readAltitude());

 }
//-----------------------------------------------------------------------------------------------
bool sepreciono (int pin){
  return digitalRead(pin) == HIGH;
}