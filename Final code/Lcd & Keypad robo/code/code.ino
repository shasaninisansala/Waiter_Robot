#include <Keypad.h>
#include <LiquidCrystal.h>
#include <SoftwareSerial.h>

// --- Bluetooth & LCD ---
SoftwareSerial BT(10, 11); // RX, TX
LiquidCrystal lcd(2, 3, 4, 5, 6, 7);

// --- Motor pins ---
const int motorPinOrder = 8;   // Motor for order delivery
const int motorPinRight = 12;  // Motor for right turn
const int motorPinLeft  = 13;  // Motor for left turn

// --- Keypad setup ---
const byte ROWS = 4;
const byte COLS = 3;

char keys[ROWS][COLS] = {
  {'1','2','3'},
  {'4','5','6'},
  {'7','8','9'},
  {'*','0','#'} // * = reset, 0 = start food select, # = send order
};

byte rowPins[ROWS] = {A0, A1, A2, A3};
byte colPins[COLS] = {A4, A5, 9};

Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

// --- Order system ---
String tableNo = "";
String foodItems[3];
int foodCount = 0;
bool tableSelected = false;
bool selectingFood = false;

String getFoodItem(char key) {
  switch (key) {
    case '1': return "Burger";
    case '2': return "Pizza";
    case '3': return "Noodles";
    case '4': return "Sandwich";
    case '5': return "FriedRice";
    case '6': return "Pasta";
    case '7': return "Salad";
    case '8': return "HotDog";
    case '9': return "IceCream";
    default: return "";
  }
}

void resetAll() {
  tableNo = "";
  foodCount = 0;
  tableSelected = false;
  selectingFood = false;
  lcd.clear();
  lcd.print("Table? 1 or 2");
}

// --- Motor functions ---
void moveOrderMotor() {
  lcd.clear();
  lcd.print("Move Forward");
  digitalWrite(motorPinOrder, HIGH);
  delay(500);
  digitalWrite(motorPinOrder, LOW);
}

void moveRightMotor() {
  lcd.clear();
  lcd.print("Turn Right");
  digitalWrite(motorPinRight, HIGH);
  delay(500);
  digitalWrite(motorPinRight, LOW);
}

void moveLeftMotor() {
  lcd.clear();
  lcd.print("Turn Left");
  digitalWrite(motorPinLeft, HIGH);
  delay(500);
  digitalWrite(motorPinLeft, LOW);
}

void setup() {
  BT.begin(9600);
  Serial.begin(9600);
  lcd.begin(16, 2);
  pinMode(motorPinOrder, OUTPUT);
  pinMode(motorPinRight, OUTPUT);
  pinMode(motorPinLeft, OUTPUT);
  resetAll();
}

void loop() {
  // --- Bluetooth check ---
  if (BT.available()) {
    String incoming = BT.readStringUntil('\n');
    incoming.trim();
    Serial.println("Received: " + incoming);

    if (incoming == "FORWARD") {
      lcd.clear();
      lcd.print("Moving Forward");
      moveOrderMotor();
    }
    else if (incoming == "RIGHT") {
      lcd.clear();
      lcd.print("Turning Right");
      moveRightMotor();
    }
    else if (incoming == "LEFT") {
      lcd.clear();
      lcd.print("Turning Left");
      moveLeftMotor();
    }
  }

  // --- Keypad input for food selection (unchanged) ---
  char key = keypad.getKey();
  if (key) {
    if (!tableSelected && (key == '1' || key == '2')) {
      tableNo = (key == '1') ? "Table01" : "Table02";
      tableSelected = true;
      lcd.clear();
      lcd.print("Selected:");
      lcd.setCursor(0, 1);
      lcd.print(tableNo);
      delay(1000);
      lcd.clear();
      lcd.print("Press 0 to add");
      lcd.setCursor(0, 1);
      lcd.print("food items");
    } 
    else if (tableSelected && !selectingFood && key == '0') {
      selectingFood = true;
      foodCount = 0;
      lcd.clear();
      lcd.print("Select Food:");
    } 
    else if (key == '*') {
      BT.write('*');
      resetAll();
    } 
    else if (selectingFood && (key >= '1' && key <= '9')) {
      if (foodCount < 3) {
        String item = getFoodItem(key);
        if (item != "") {
          foodItems[foodCount] = item;
          foodCount++;
          lcd.clear();
          lcd.print("Added:");
          lcd.setCursor(0, 1);
          lcd.print(item);
          delay(1000);
          lcd.clear();
          lcd.print("Items: ");
          lcd.print(foodCount);
        }
      } else {
        lcd.clear();
        lcd.print("Max 3 items");
        delay(1000);
        lcd.clear();
        lcd.print("Press # to Send");
      }
    } 
    else if (key == '#' && selectingFood && foodCount > 0) {
      String message = tableNo + "\n";
      for (int i = 0; i < foodCount; i++) {
        message += foodItems[i] + "\n";
      }

      BT.print(message);
      Serial.println("Sent:\n" + message);

      lcd.clear();
      lcd.print("Order Sent!");
      delay(1500);

      moveOrderMotor();
      resetAll();
    }
  }
}
