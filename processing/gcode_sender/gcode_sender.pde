/**
 * gcode_sender.pde
 *
 * Processing sketch to stream G-code files to the CNC plotter over serial.
 * Use keyboard controls to jog the machine manually or stream a G-code file.
 *
 * Controls:
 *   p           - Select serial port
 *   g           - Load and stream a G-code file
 *   x           - Stop streaming
 *   h           - Go to home (0, 0, 0)
 *   0           - Reconnect serial port
 *   $           - Display GRBL settings
 *   1 / 2 / 3   - Set jog speed (0.001 / 0.01 / 0.1 inches per step)
 *   Arrow keys  - Jog X/Y axis
 *   Page Up/Down - Jog Z axis
 */

import java.awt.event.KeyEvent;
import javax.swing.JOptionPane;
import processing.serial.*;


// =====================
//   CONFIGURATION
// =====================

Serial port = null;

// Set the port name for your OS, or leave null to select interactively with 'p'
String portname = null;
// String portname = Serial.list()[0]; // macOS
// String portname = "/dev/ttyUSB0";   // Linux
// String portname = "COM6";           // Windows

boolean streaming = false;
float   speed     = 0.001;  // Jog step size in inches

String[] gcode;
int i = 0;


// =====================
//   SERIAL HELPERS
// =====================

void openSerialPort() {
  if (portname == null) return;
  if (port != null) port.stop();
  port = new Serial(this, portname, 9600);
  port.bufferUntil('\n');
}

void selectSerialPort() {
  String result = (String) JOptionPane.showInputDialog(
    this,
    "Select the serial port that corresponds to your Arduino board.",
    "Select serial port",
    JOptionPane.PLAIN_MESSAGE,
    null,
    Serial.list(),
    0
  );

  if (result != null) {
    portname = result;
    openSerialPort();
  }
}


// =====================
//   SETUP & DRAW
// =====================

void setup() {
  size(500, 250);
  openSerialPort();
}

void draw() {
  background(0);
  fill(255);

  int y = 24, dy = 12;
  text("── KEYBOARD CONTROLS ──",              12, y); y += dy + 4;
  text("p              Select serial port",    12, y); y += dy;
  text("g              Load & stream G-code",  12, y); y += dy;
  text("x              Stop streaming",        12, y); y += dy;
  text("h              Go home (0,0,0)",       12, y); y += dy;
  text("0              Reconnect serial",      12, y); y += dy;
  text("$              Show GRBL settings",    12, y); y += dy;
  text("1 / 2 / 3      Jog speed: 0.001 / 0.01 / 0.1 in", 12, y); y += dy;
  text("Arrow keys     Jog X/Y",               12, y); y += dy;
  text("Page Up/Down   Jog Z",                 12, y); y += dy;

  y = height - dy;
  text("Jog speed : " + speed + " in/step",   12, y); y -= dy;
  text("Serial port: " + portname,            12, y);
}


// =====================
//   KEYBOARD INPUT
// =====================

void keyPressed() {
  // Jog speed shortcuts
  if (key == '1') speed = 0.001;
  if (key == '2') speed = 0.01;
  if (key == '3') speed = 0.1;

  // Manual jogging (only when not streaming)
  if (!streaming && port != null) {
    if (keyCode == LEFT)  port.write("G91\nG20\nG00 X-" + speed + " Y0 Z0\n");
    if (keyCode == RIGHT) port.write("G91\nG20\nG00 X"  + speed + " Y0 Z0\n");
    if (keyCode == UP)    port.write("G91\nG20\nG00 X0 Y"  + speed + " Z0\n");
    if (keyCode == DOWN)  port.write("G91\nG20\nG00 X0 Y-" + speed + " Z0\n");
    if (keyCode == KeyEvent.VK_PAGE_UP)   port.write("G91\nG20\nG00 X0 Y0 Z"  + speed + "\n");
    if (keyCode == KeyEvent.VK_PAGE_DOWN) port.write("G91\nG20\nG00 X0 Y0 Z-" + speed + "\n");

    if (key == 'h') port.write("G90\nG20\nG00 X0 Y0 Z0\n");
    if (key == '$') port.write("$$\n");
  }

  // Serial port controls
  if (key == '0') openSerialPort();
  if (key == 'p') selectSerialPort();

  // Start G-code streaming
  if (!streaming && key == 'g') {
    gcode = null;
    i = 0;
    println("Loading G-code file...");
    selectInput("Select a G-code file:", "fileSelected", null);
  }

  // Stop streaming
  if (key == 'x') streaming = false;
}


// =====================
//   FILE LOADING
// =====================

void fileSelected(File selection) {
  if (selection == null) {
    println("No file selected.");
    return;
  }
  println("File: " + selection.getAbsolutePath());
  gcode = loadStrings(selection.getAbsolutePath());
  if (gcode == null) return;
  streaming = true;
  stream();
}


// =====================
//   G-CODE STREAMING
// =====================

void stream() {
  if (!streaming) return;

  // Skip blank lines
  while (true) {
    if (i == gcode.length) {
      streaming = false;
      println("Streaming complete.");
      return;
    }
    if (gcode[i].trim().length() != 0) break;
    i++;
  }

  println(gcode[i]);
  port.write(gcode[i] + '\n');
  i++;
}

// Called when Arduino replies with "ok" or "error"
void serialEvent(Serial p) {
  String s = p.readStringUntil('\n');
  if (s == null) return;
  println(s.trim());
  if (s.trim().startsWith("ok"))    stream();
  if (s.trim().startsWith("error")) stream();
}
