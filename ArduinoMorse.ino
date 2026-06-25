#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Configuración de pines
const int buttonPin = 2;
const int ledPin = 13;
const int buzzerPin = 8;

LiquidCrystal_I2C lcd(0x27, 16, 2);

// Umbrales de temporización
const unsigned long debounceDelay = 20;
const unsigned long dotDashThreshold = 200;  // mantener pulsado más que esto = raya
const unsigned long letterGap = 500;
const unsigned long wordGap = 3000;

// Variables de estado
unsigned long pressedTime = 0;
unsigned long releasedTime = 0;
bool isPressed = false;
bool letterProcessed = true;
bool wordProcessed = true;

String morseSequence = "";
String decodedText = "";  // Búfer para la línea superior del LCD (máx. 16 caracteres)

const int buzzerFrequency = 1000;

char decodeMorse(String morse) {
    if (morse == ".-")   return 'A'; if (morse == "-...") return 'B';
    if (morse == "-.-.") return 'C'; if (morse == "-..")  return 'D';
    if (morse == ".")    return 'E'; if (morse == "..-.") return 'F';
    if (morse == "--.")  return 'G'; if (morse == "....") return 'H';
    if (morse == "..")   return 'I'; if (morse == ".---") return 'J';
    if (morse == "-.-")  return 'K'; if (morse == ".-..") return 'L';
    if (morse == "--")   return 'M'; if (morse == "-.")   return 'N';
    if (morse == "---")  return 'O'; if (morse == ".--.") return 'P';
    if (morse == "--.-") return 'Q'; if (morse == ".-.")  return 'R';
    if (morse == "...")  return 'S'; if (morse == "-")    return 'T';
    if (morse == "..-")  return 'U'; if (morse == "...-") return 'V';
    if (morse == ".--")  return 'W'; if (morse == "-..-") return 'X';
    if (morse == "-.--") return 'Y'; if (morse == "--..") return 'Z';
    if (morse == "-----") return '0'; if (morse == ".----") return '1';
    if (morse == "..---") return '2'; if (morse == "...--") return '3';
    if (morse == "....-") return '4'; if (morse == ".....") return '5';
    if (morse == "-....") return '6'; if (morse == "--...") return '7';
    if (morse == "---..") return '8'; if (morse == "----.") return '9';
    return '?';
}

// Actualiza la línea superior del LCD con texto desplazable
void updateLcdUpperLine() {
    lcd.setCursor(0, 0);
    String displayText = decodedText;
    if (displayText.length() > 16) {
        displayText = displayText.substring(displayText.length() - 16);
    }
    lcd.print(displayText);
    // Borra cualquier espacio sobrante si el texto tiene menos de 16 caracteres
    for (int i = displayText.length(); i < 16; i++) lcd.print(" ");
}

// Actualiza la línea inferior con la secuencia actual de puntos/rayas
void updateLcdLowerLine() {
    lcd.setCursor(0, 1);
    lcd.print(morseSequence);
    // Borra el resto de la línea
    for (int i = morseSequence.length(); i < 16; i++) lcd.print(" ");
}

void setup() {
    pinMode(buttonPin, INPUT_PULLUP);
    pinMode(ledPin, OUTPUT);
    pinMode(buzzerPin, OUTPUT);

    // Inicializa el LCD I2C
    lcd.init();
    lcd.backlight();  // Enciende la retroiluminación de la pantalla
    lcd.clear();

    Serial.begin(9600);
    Serial.println("--- Sistema listo. Introduzca código Morse ---");

    // Muestra el mensaje de bienvenida
    lcd.setCursor(0, 0);
    lcd.print("System Ready...");
    delay(1000);
    lcd.clear();
}

void loop() {
    int currentButtonState = digitalRead(buttonPin);
    unsigned long currentTime = millis();

    // Botón pulsado
    if (currentButtonState == LOW && !isPressed) {
        if (currentTime - releasedTime > debounceDelay) {
            pressedTime = currentTime;
            digitalWrite(ledPin, HIGH);
            tone(buzzerPin, buzzerFrequency);
            isPressed = true;
            letterProcessed = false;
            wordProcessed = false;
        }
    }

    // Botón soltado
    if (currentButtonState == HIGH && isPressed) {
        if (currentTime - pressedTime > debounceDelay) {
            releasedTime = currentTime;
            digitalWrite(ledPin, LOW);
            noTone(buzzerPin);
            isPressed = false;

            unsigned long pressDuration = releasedTime - pressedTime;
            morseSequence += (pressDuration < dotDashThreshold) ? "." : "-";
            updateLcdLowerLine();
        }
    }

    // Tiempo entre letras superado: decodifica
    if (!isPressed && !letterProcessed && (currentTime - releasedTime > letterGap)) {
        char letter = decodeMorse(morseSequence);
        Serial.print(letter);
        decodedText += letter;
        if (decodedText.length() > 32) {           // mantiene el búfer acotado
            decodedText = decodedText.substring(decodedText.length() - 32);
        }
        updateLcdUpperLine();
        morseSequence = "";
        updateLcdLowerLine();
        letterProcessed = true;
    }

    // Tiempo entre palabras superado: añade un espacio
    if (!isPressed && !wordProcessed && (currentTime - releasedTime > wordGap)) {
        Serial.print(" ");
        decodedText += " ";
        if (decodedText.length() > 32) {
            decodedText = decodedText.substring(decodedText.length() - 32);
        }
        updateLcdUpperLine();
        wordProcessed = true;
    }
}