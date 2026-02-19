#include <Servo.h>
#include "A4988.h"

#define LINE_BUFFER_LENGTH 512

// Servo positions for pen up and pen down
const int penZUp   = 75;
const int penZDown = 82;

// Servo connected to PWM pin 22
const int penServoPin = 22;

// Steps per revolution (tuned for DVD stepper motors)
const int stepsPerRevolution = 20;

// Servo object to control the Z-axis pen
Servo penServo;

// Stepper motor objects using A4988 driver
// A4988(steps, dir_pin, step_pin, ms1, ms2, ms3)
A4988 stepperX(20, 25, 24, 32, 33, 34);
A4988 stepperY(20, 28, 27, 38, 39, 40);

// Structure to hold a 3D coordinate point
struct point {
  float x;
  float y;
  float z;
};

// Current position of the plot head
struct point actuatorPos;

// Motion settings
float StepInc   = 1;
int   StepDelay = 0;
int   LineDelay = 0;
int   penDelay  = 50;

// Steps per millimeter — calibrate by running 100 steps and measuring distance
float StepsPerMillimeterX = 12.50;
float StepsPerMillimeterY = 18.00;

// Drawing area limits in mm
float Xmin = 0;
float Xmax = 160;
float Ymin = 0;
float Ymax = 240;
float Zmin = 0;
float Zmax = 1;

float Xpos = Xmin;
float Ypos = Ymin;
float Zpos = Zmax;

// Set to true to enable verbose serial debug output
boolean verbose = false;


// =====================
//   SETUP
// =====================
void setup() {
  Serial.begin(9600);

  penServo.attach(penServoPin);
  penServo.write(penZUp);
  delay(100);

  stepperX.setRPM(600);
  stepperY.setRPM(600);

  pinMode(23, OUTPUT);
  pinMode(26, OUTPUT);
  digitalWrite(23, LOW);
  digitalWrite(26, LOW);

  Serial.println("Mini CNC Plotter alive and kicking!");
  Serial.print("X range is from ");
  Serial.print(Xmin);
  Serial.print(" to ");
  Serial.print(Xmax);
  Serial.println(" mm.");
  Serial.print("Y range is from ");
  Serial.print(Ymin);
  Serial.print(" to ");
  Serial.print(Ymax);
  Serial.println(" mm.");
}


// =====================
//   MAIN LOOP
// =====================
void loop() {
  delay(100);

  char line[LINE_BUFFER_LENGTH];
  char c;
  int  lineIndex;
  bool lineIsComment, lineSemiColon;

  lineIndex    = 0;
  lineSemiColon = false;
  lineIsComment = false;

  while (1) {
    while (Serial.available() > 0) {
      c = Serial.read();

      if ((c == '\n') || (c == '\r')) {
        if (lineIndex > 0) {
          line[lineIndex] = '\0';
          if (verbose) {
            Serial.print("Received : ");
            Serial.println(line);
          }
          processIncomingLine(line, lineIndex);
          lineIndex = 0;
        }
        lineIsComment = false;
        lineSemiColon = false;
        Serial.println("ok");

      } else {
        if (lineIsComment || lineSemiColon) {
          if (c == ')') lineIsComment = false;
        } else {
          if (c <= ' ') {
            // Throw away whitespace and control characters
          } else if (c == '/') {
            // Block delete not supported — ignore
          } else if (c == '(') {
            lineIsComment = true;
          } else if (c == ';') {
            lineSemiColon = true;
          } else if (lineIndex >= LINE_BUFFER_LENGTH - 1) {
            Serial.println("ERROR - lineBuffer overflow");
            lineIsComment = false;
            lineSemiColon = false;
          } else if (c >= 'a' && c <= 'z') {
            line[lineIndex++] = c - 'a' + 'A'; // Convert to uppercase
          } else {
            line[lineIndex++] = c;
          }
        }
      }
    }
  }
}


// =====================
//   G-CODE PARSER
// =====================
void processIncomingLine(char* line, int charNB) {
  int currentIndex = 0;
  char buffer[64];
  struct point newPos;

  newPos.x = 0.0;
  newPos.y = 0.0;

  while (currentIndex < charNB) {
    switch (line[currentIndex++]) {

      case 'U':
        penUp();
        break;

      case 'D':
        penDown();
        break;

      case 'G':
        buffer[0] = line[currentIndex++];
        buffer[1] = '\0';

        switch (atoi(buffer)) {
          case 0:
          case 1: {
            // G0/G1 — Move command
            char* indexX = strchr(line + currentIndex, 'X');
            char* indexY = strchr(line + currentIndex, 'Y');

            if (indexY <= 0) {
              newPos.x = atof(indexX + 1);
              newPos.y = actuatorPos.y;
            } else if (indexX <= 0) {
              newPos.y = atof(indexY + 1);
              newPos.x = actuatorPos.x;
            } else {
              newPos.y  = atof(indexY + 1);
              indexY    = '\0';
              newPos.x  = atof(indexX + 1);
            }

            drawLine(newPos.x, newPos.y);
            actuatorPos.x = newPos.x;
            actuatorPos.y = newPos.y;
            break;
          }
        }
        break;

      case 'M':
        buffer[0] = line[currentIndex++];
        buffer[1] = line[currentIndex++];
        buffer[2] = line[currentIndex++];
        buffer[3] = '\0';

        switch (atoi(buffer)) {
          case 300: {
            char* indexS = strchr(line + currentIndex, 'S');
            float Spos   = atof(indexS + 1);
            if (Spos == 82) penDown();
            if (Spos == 75) penUp();
            break;
          }
          case 114:
            Serial.print("Absolute position : X = ");
            Serial.print(actuatorPos.x);
            Serial.print(" - Y = ");
            Serial.println(actuatorPos.y);
            break;
          default:
            Serial.print("Command not recognized : M");
            Serial.println(buffer);
        }
        break;
    }
  }
}


// =====================
//   LINE DRAWING
//   Bresenham's algorithm
// =====================
void drawLine(float x1, float y1) {
  if (verbose) {
    Serial.print("Target: ");
    Serial.print(x1); Serial.print(", "); Serial.println(y1);
  }

  // Clamp to drawing area
  x1 = constrain(x1, Xmin, Xmax);
  y1 = constrain(y1, Ymin, Ymax);

  // Convert mm to steps
  x1 = (int)(x1 * StepsPerMillimeterX);
  y1 = (int)(y1 * StepsPerMillimeterY);

  float x0 = Xpos;
  float y0 = Ypos;

  long dx = abs(x1 - x0);
  long dy = abs(y1 - y0);
  int  sx = (x0 < x1) ?  StepInc : -StepInc;
  int  sy = (y0 < y1) ?  StepInc : -StepInc;

  long i, over = 0;

  if (dx > dy) {
    for (i = 0; i < dx; ++i) {
      stepperX.move(sx);
      over += dy;
      if (over >= dx) {
        over -= dx;
        stepperY.move(sy);
      }
      delay(StepDelay);
    }
  } else {
    for (i = 0; i < dy; ++i) {
      stepperY.move(sy);
      over += dx;
      if (over >= dy) {
        over -= dy;
        stepperX.move(sx);
      }
      delay(StepDelay);
    }
  }

  delay(LineDelay);

  // Update current position
  Xpos = x1;
  Ypos = y1;
}


// =====================
//   PEN CONTROL
// =====================
void penUp() {
  penServo.write(penZUp);
  delay(penDelay);
  Zpos = Zmax;
  digitalWrite(15, LOW);
  digitalWrite(16, HIGH);
  if (verbose) Serial.println("Pen up!");
}

void penDown() {
  penServo.write(penZDown);
  delay(penDelay);
  Zpos = Zmin;
  digitalWrite(15, HIGH);
  digitalWrite(16, LOW);
  if (verbose) Serial.println("Pen down.");
}
