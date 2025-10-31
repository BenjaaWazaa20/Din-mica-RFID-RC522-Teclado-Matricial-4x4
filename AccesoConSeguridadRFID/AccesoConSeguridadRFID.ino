#include <SPI.h>
#include <MFRC522.h>
#include <Keypad.h>

// Definiciones para MFRC522
#define RST_PIN A0           // Pin de Reset del RC522
#define SS_PIN 10           // Pin Slave Select (SDA) del RC522
MFRC522 mfrc522(SS_PIN, RST_PIN);  // Crea instancia del MFRC522

// UID de la tarjeta maestra (reemplaza con el tuyo)
// Puedes obtener este valor ejecutando el ejemplo "DumpInfo" de la librería MFRC522
byte tarjeta_valida[] = {0x77, 0x6D, 0x1E, 0x3C}; // Ejemplo de UID

// Definiciones para Keypad 4x4
const byte FILAS = 4; // Cuatro filas
const byte COLS = 4;  // Cuatro columnas

// Mapa de teclas del teclado 4x4
char keys[FILAS][COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};

// Pines de conexión a Arduino para las Filas (conectados a pines 9, 8, 7, 6)
byte pinFilas[FILAS] = {9, 8, 7, 6}; // Nota: El pin 9 se comparte con RST del RFID.
// Pines de conexión a Arduino para las Columnas (conectados a pines 5, 4, 3, 2)
byte pinColumnas[COLS] = {5, 4, 3, 2};

// Crea instancia del teclado
Keypad keypad = Keypad(makeKeymap(keys), pinFilas, pinColumnas, FILAS, COLS);

// Pin para la cerradura o LED de acceso
const int PIN_ACCESO = A1; // Usaremos un pin analógico como digital para el ejemplo
const String CLAVE_MAESTRA = "1234"; // Contraseña de acceso (máximo 4 caracteres)
String clave_ingresada = "";

void setup() {
  Serial.begin(9600);
  SPI.begin();           // Inicializa el bus SPI
  mfrc522.PCD_Init();    // Inicializa el módulo MFRC522

  pinMode(PIN_ACCESO, OUTPUT);
  digitalWrite(PIN_ACCESO, LOW); // Cerradura inicialmente bloqueada

  Serial.println("Control de Acceso - RFID y Teclado");
  Serial.println("Acerca tarjeta o introduce clave:");
}

void loop() {
  // ------------------------------------
  // 1. LECTURA RFID
  // ------------------------------------
  if (mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial()) {
    if (compararUID(mfrc522.uid.uidByte, tarjeta_valida)) {
      accesoPermitido("RFID");
    } else {
      accesoDenegado("RFID Invalido");
    }
    mfrc522.PICC_HaltA(); // Detiene la comunicación con la tarjeta actual
    mfrc522.PCD_StopCrypto1(); // Detiene el cifrado
  }

  // ------------------------------------
  // 2. LECTURA TECLADO
  // ------------------------------------
  char key = keypad.getKey();

  if (key) {
    if (key >= '0' && key <= '9') { // Si es un dígito
      if (clave_ingresada.length() < 4) {
        clave_ingresada += key;
        Serial.print(key); // 
      }
    } else if (key == '#') { // Tecla de confirmación
      Serial.println();
      if (clave_ingresada == CLAVE_MAESTRA) {
        accesoPermitido("Contrasena");
      } else {
        accesoDenegado("Clave Incorrecta");
      }
      clave_ingresada = ""; // Reinicia la clave
    } else if (key == '*') { // Tecla de borrado o reinicio
      clave_ingresada = "";
      Serial.println("\nClave borrada.");
    }
  }
}

// Función para comparar el UID leído con el UID válido
bool compararUID(byte *buffer1, byte *buffer2) {
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    if (buffer1[i] != buffer2[i]) {
      return false;
    }
  }
  return true;
}

// Función de acceso permitido
void accesoPermitido(String metodo) {
  Serial.println("ACCESO PERMITIDO por " + metodo);
  digitalWrite(PIN_ACCESO, HIGH); // Abre la cerradura
  delay(3000);                    // Tiempo de acceso (3 segundos)
  digitalWrite(PIN_ACCESO, LOW);  // Bloquea la cerradura 
}

// Función de acceso denegado
void accesoDenegado(String razon) {
  Serial.println("ACCESO DENEGADO: " + razon);
  // Opcional: Agregar un buzzer para sonido de error
  delay(1000);
}