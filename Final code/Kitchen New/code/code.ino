#include <LiquidCrystal.h>
#include <SoftwareSerial.h>
#include <Keypad.h>

// --- Bluetooth & LCD ---
SoftwareSerial BT(10, 11); // RX, TX
LiquidCrystal lcd(2, 3, 4, 5, 6, 7);

// --- Pushbuttons ---
const int buttonOrder = 8;      // Send Order
const int buttonTable1 = 12;    // Show Table 01
const int buttonTable2 = 13;    // Show Table 02
int lastOrderState = HIGH;
int lastTable1State = HIGH;
int lastTable2State = HIGH;

// --- Keypad Setup ---
const byte ROWS = 4;
const byte COLS = 3;
char keys[ROWS][COLS] = {
  {'1','2','3'},
  {'4','5','6'},
  {'7','8','9'},
  {'*','0','#'}
};
byte rowPins[ROWS] = {A0, A1, A2, A3};
byte colPins[COLS] = {A4, A5, 9};

Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

// --- LCD Line Buffers ---
String lines[4];
int lineIndex = 0;
String currentLine = "";

bool showingTable = false;  // Flag for table display

void setup() {
  BT.begin(9600);
  Serial.begin(9600);
  lcd.begin(16, 4);
  lcd.clear();
  lcd.print("Waiting Order...");

  pinMode(buttonOrder, INPUT_PULLUP);
  pinMode(buttonTable1, INPUT_PULLUP);
  pinMode(buttonTable2, INPUT_PULLUP);
}

void loop() {
  // --- Button (Send Order) ---
  int orderState = digitalRead(buttonOrder);
  if (orderState == LOW && lastOrderState == HIGH) {
    BT.println("1");  
    Serial.println("Button pressed - order sent");

    lcd.clear();
    lcd.print("Order Sent!");
    delay(500);
    lcd.clear();
    lcd.print("Waiting Order...");
    showingTable = false;
    delay(200);
  }
  lastOrderState = orderState;

  // --- Table Buttons ---
  int table1State = digitalRead(buttonTable1);
  int table2State = digitalRead(buttonTable2);

  if (table1State == LOW && lastTable1State == HIGH) {
    lcd.clear();
    lcd.print("Table 01");
    showingTable = true;
    delay(200);
  }

  if (table2State == LOW && lastTable2State == HIGH) {
    lcd.clear();
    lcd.print("Table 02");
    showingTable = true;
    delay(200);
  }

  lastTable1State = table1State;
  lastTable2State = table2State;

  // --- Keypad Control ---
  char key = keypad.getKey();
  if (key) {
    // Stop showing table when a key is pressed
    if (showingTable) {
      lcd.clear();
      lcd.print("Waiting Order...");
      showingTable = false;
      delay(200);
    }

    switch (key) {
      case '1':
        BT.println("FORWARD");
        Serial.println("Key 1 pressed - Forward");
        lcd.clear();
        lcd.print("Robot Forward");
        break;

      case '2':
        BT.println("RIGHT");
        Serial.println("Key 2 pressed - Right");
        lcd.clear();
        lcd.print("Robot Right");
        break;

      case '3':
        BT.println("LEFT");
        Serial.println("Key 3 pressed - Left");
        lcd.clear();
        lcd.print("Robot Left");
        break;

      default:
        break;
    }
    delay(500);
    lcd.clear();
    lcd.print("Waiting Order...");
  }

  // --- Bluetooth Receive Display ---
  if (BT.available()) {
    char c = BT.read();

    if (c == '*') {
      lcd.clear();
      lcd.print("Waiting Order...");
      lineIndex = 0;
      currentLine = "";
    }
    else if (c == '\n') {
      if (lineIndex < 4) {
        lines[lineIndex] = currentLine;
        lineIndex++;
        currentLine = "";

        if (lineIndex == 4 || BT.available() == 0) {
          lcd.clear();
          for (int i = 0; i < lineIndex; i++) {
            lcd.setCursor(0, i);
            lcd.print(lines[i]);
          }
        }
      }
    } else {
      currentLine += c;
    }
  }
}
