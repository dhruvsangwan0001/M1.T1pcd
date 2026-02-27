volatile bool button1Flag = false; // Set by ISR when the button is being pressed
volatile bool timerFlag   = false; 

volatile byte lastPortBState; // For detecting the changes on the Port B and the use of byte instead of int is to save memory as we only care about 8 bits of the port.

bool yellowLedState = false; // For tracking the state of the yellow LED to toggle it in the button interrupt
bool greenLedState  = false; // For tracking the state of the green LED to toggle it in the timer interrupt
bool objectInRange  = false;   // for tracking if an object is currently in range of the ultrasonic sensor

// Ultrasonic pins
#define TRIG_PIN 8
#define ECHO_PIN 9

// Pin 
#define BUTTON_PIN 10    
#define PIR_PIN    7
#define YELLOW_LED 3
#define BLUE_LED   6
#define GREEN_LED  5

void setup() {
  Serial.begin(9600);

  pinMode(BUTTON_PIN, INPUT_PULLUP); // Use internal pull up resistor for the button because we want it to read HIGH when not pressed and LOW when pressed.
  pinMode(PIR_PIN, INPUT);

  pinMode(YELLOW_LED, OUTPUT);
  pinMode(BLUE_LED, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(YELLOW_LED, LOW);

  lastPortBState = PINB; // Initializing the last state of the Port B to the current state to avoid false triggers on startup of simulation code.

  // Enables the pin Change interrupt for the port B
  PCICR |= (1 << PCIE0);
  // Enable PCINT2 (D10 / PB2)
  PCMSK0 |= (1 << PCINT2);
  setupTimer1();
}

void loop() {
  // when button presses it toggles the yellow led.
  if (button1Flag) {
    button1Flag = false;

    yellowLedState = !yellowLedState;
    digitalWrite(YELLOW_LED, yellowLedState);
    Serial.println("Button Pressed"); // prints after the button is pressed 

    if (yellowLedState)
      Serial.println("Yellow LED ON");
    else
      Serial.println("Yellow LED OFF");
  }

  // ULTRASONIC CHECK
  long distance = getDistance(); 

  if (distance > 0 && distance <= 20) { // Check if the distance is valid and within the range of 20 cm
    if (!objectInRange) {
      objectInRange = true;
      Serial.println("Object is in range of 20 cm");
    }
  } 
  else {
    if (objectInRange) {
      objectInRange = false;
      Serial.println("Object moved out of range");
    }
  }

  static bool lastPirState = LOW; 
  bool currentPirState = digitalRead(PIR_PIN); // Read the current state of the PIR sensor 

  if (currentPirState != lastPirState) {
    if (currentPirState == HIGH) {
      digitalWrite(BLUE_LED, HIGH); // Turn on the blue LED when motion is detected on the pir sensor
      Serial.println("Motion Detected - Blue LED ON");
    } else {
      digitalWrite(BLUE_LED, LOW);
      Serial.println("Motion Stopped - Blue LED OFF"); // Turn off the blue LED when motion stops on the pir sensor
    }
    lastPirState = currentPirState; // Update the last state of the PIR sensor for the next loop iteration
  }

  if (timerFlag) {
    timerFlag = false;
    greenLedState = !greenLedState; // Toggle the state of the green LED in every 0.5 seconds
    digitalWrite(GREEN_LED, greenLedState); // Update the green LED state based on the timer interrupt

    if (greenLedState)
      Serial.println("Green LED ON");
    else
      Serial.println("Green LED OFF");
  }
}

long getDistance() {
  digitalWrite(TRIG_PIN, LOW); 
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  long duration = pulseIn(ECHO_PIN, HIGH, 30000); 
  if (duration == 0) return -1;
  long distance = duration * 0.034 / 2; // Convert duration to distance in cm speed of sound is 0.034 cm/µs and we divide by 2  becasue sounds first travel and back.
  return distance;
}

ISR(PCINT0_vect) {
  byte currentState = PINB; // Read the current state of Port B
  byte changed = currentState ^ lastPortBState; 

  if (changed & (1 << PB2)) { // Check if the change is on the button pin D10
    if (!(currentState & (1 << PB2))) {
      button1Flag = true;
    }
  }
  lastPortBState = currentState; // Update the last state of Port B for the next interrupt
}
void setupTimer1() {
  noInterrupts();

  TCCR1A = 0; // 
  TCCR1B = 0; 
  TCNT1  = 0; // Reset the timer count to 0
  OCR1A = 7812;  //  0.5 second 
  TCCR1B |= (1 << WGM12); 
  TCCR1B |= (1 << CS12) | (1 << CS10);
  TIMSK1 |= (1 << OCIE1A);
  interrupts();
}
ISR(TIMER1_COMPA_vect) {
  timerFlag = true;
}
