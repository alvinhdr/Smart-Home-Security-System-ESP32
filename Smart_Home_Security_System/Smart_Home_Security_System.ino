#include <WiFi.h>
#include <Web server.h>
#include <NTPClient.h>
#include <WiFiUdp.h>
// Inisialisasi Nama dan Password WiFi
const char* ssid = "galak";
const char* password = "duatigasatu";
Web server server(80);
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", 7 * 3600, 60000); // GMT+7 for Indonesia
// Inisalisasi Pin
#define BUZZER_PIN 16
#define LED_RED_PIN 25
#define LED_GREEN_PIN 26
#define IR_SENSOR_PIN_1 32 // Sensor IR untuk pintu
#define IR_SENSOR_PIN_2 33 // Sensor IR untuk teras
bool systemEnabled = false;
String dataLog = "";
void handleRoot() {
server.send(200, "text/html", R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Smart Home Security System</title>
<style>
body {
margin: 0;
padding: 0;
font-family: Arial, sans-serif;
background-color: #1b2a4e;
color: #fff;
display: flex;
flex-direction: column;
justify-content: center;
align-items: center;
height: 100vh;
}
h1 {
font-size: 2.5em;
margin: 0;
}
h2 {
font-size: 1.2em;
margin: 10px 0;
font-weight: normal;
}
.button-container {
margin-top: 20px;
display: flex;
justify-content: center;
gap: 10px;
}
.button {
font-size: 1.2em;
font-weight: bold;
width: 120px;
height: 50px;
border: none;
border-radius: 10px;
cursor: pointer;
margin: 0 5px;
transition: transform 0.2s;
}
.button:active {
transform: scale(0.95);
}
.on-button {
background-color: #3cfc79;
color: #000;
}
.off-button {
background-color: #ff3c3c;
color: #fff;
}
.log-button {
background-color: #007bff;
color: #fff;
}
.on-button:hover {
background-color: #34d76b;
}
.off-button:hover {
background-color: #e23535;
}
.log-container {
margin-top: 20px;
width: 90%;
height: 200px;
overflow-y: scroll;
background-color: #ffffff;
color: #000;
border-radius: 10px;
padding: 10px;
font-family: monospace;
font-size: 1em;
border: 2px solid #ccc;
white-space: pre-wrap;
}
.status {
margin-top: 10px;
font-size: 1.2em;
color: #fff;
}
</style>
</head>
<body>
<h1>Smart Home Security System</h1>
<h2>Infrared and IoT Integration using ESP32</h2>
<div class="button-container">
<button class="button on-button" onclick="sendCommand('ON')">ON</button>
<button class="button off-button" onclick="sendCommand('OFF')">OFF</button>
<button class="button log-button" onclick="resetLog()">Reset Log</button>
</div>
<p class="status" id="systemStatus">System Status: Loading...</p>
<div class="log-container" id="logBox">
Loading logs...
</div>
<script>
function sendCommand(command) {
fetch(`/control?command=${command}`)
.then(response => {
if (response.ok) {
updateStatus(command === 'ON' ? 'Active' : 'Inactive');
alert(`Command '${command}' sent successfully!`);
} else {
alert(`Failed to send command '${command}'.`);
}
})
.catch(error => {
alert('Error: ' + error.message);
});
}
function resetLog() {
fetch('/resetLog')
.then(response => {
if (response.ok) {
document.getElementById("logBox").innerHTML = "Logs cleared.";
} else {
alert('Failed to reset log.');
}
})
.catch(error => {
alert('Error: ' + error.message);
});
}
function updateLog() {
fetch('/getLog')
.then(response => response.text())
.then(data => {
document.getElementById("logBox").innerHTML = data;
})
.catch(error => {
document.getElementById("logBox").innerHTML = "Error loading logs.";
});
}
function updateStatus(status) {
document.getElementById("systemStatus").innerText = `System Status:
${status}`;
}
setInterval(updateLog, 3000); // Update log every 3 seconds
</script>
</body>
</html>
)rawliteral");
}
void handleControl() {
if (server.hasArg("command")) {
String command = server.arg("command");
Serial.println("Command received: " + command);
if (command == "ON") {
systemEnabled = true;
server.send(200, "text/plain", "System Enabled");
} else if (command == "OFF") {
systemEnabled = false;
digitalWrite(LED_RED_PIN, HIGH);
digitalWrite(LED_GREEN_PIN, LOW);
ledcWriteTone(0, 0); // Ensure buzzer is off
server.send(200, "text/plain", "System Disabled");
} else {
server.send(400, "text/plain", "Invalid Command");
}
} else {
server.send(400, "text/plain", "No Command Sent");
}
}
void handleGetLog() {
server.send(200, "text/plain", dataLog);
}
void handleResetLog() {
dataLog = "";
server.send(200, "text/plain", "Data log has been reset");
}
void logData() {
String dateTime = timeClient.getFormattedTime();
String sensorPintu = digitalRead(IR_SENSOR_PIN_1) == LOW ? "Tertutup" :
"Terbuka";
String sensorTeras = digitalRead(IR_SENSOR_PIN_2) == LOW ? "Gerakan" : "Tidak";
String ledHijau = digitalRead(LED_GREEN_PIN) == HIGH ? "ON" : "OFF";
String ledMerah = digitalRead(LED_RED_PIN) == HIGH ? "ON" : "OFF";
String buzzer = ledcRead(0) > 0 ? "ON" : "OFF";
dataLog += "Time: " + dateTime + "\n" +
"Sensor Pintu: " + sensorPintu + "\n" +
"Sensor Teras: " + sensorTeras + "\n" +
"LED Hijau: " + ledHijau + "\n" +
"LED Merah: " + ledMerah + "\n" +
"Buzzer: " + buzzer + "\n\n";
}
void setup() {
Serial.begin(115200);
WiFi.begin(ssid, password);
Serial.print("Connecting to WiFi");
while (WiFi.status() != WL_CONNECTED) {
delay(1000);
Serial.print(".");
}
Serial.println("Connected to WiFi");
Serial.print("IP Address: ");
Serial.println(WiFi.localIP());
timeClient.begin();
pinMode(LED_RED_PIN, OUTPUT);
pinMode(LED_GREEN_PIN, OUTPUT);
pinMode(IR_SENSOR_PIN_1, INPUT);
pinMode(IR_SENSOR_PIN_2, INPUT);
ledcAttach(BUZZER_PIN, 1000, 8);
server.on("/", handleRoot);
server.on("/control", handleControl);
server.on("/getLog", handleGetLog);
server.on("/resetLog", handleResetLog);
server.begin();
Serial.println("Web server started");
xTaskCreatePinnedToCore(taskPintu, "TaskPintu", 1000, NULL, 1, NULL, 1);
xTaskCreatePinnedToCore(taskTeras, "TaskTeras", 1000, NULL, 1, NULL, 0);
}
void loop() {
server.handleClient();
timeClient.update();
if (systemEnabled) {
logData();
delay(5000);
}
}
void taskPintu(void* parameter) {
while (true) {
if (systemEnabled) {
int ir1Status = digitalRead(IR_SENSOR_PIN_1);
if (ir1Status == LOW) {
digitalWrite(LED_RED_PIN, LOW);
digitalWrite(LED_GREEN_PIN, HIGH);
} else {
digitalWrite(LED_RED_PIN, HIGH);
digitalWrite(LED_GREEN_PIN, LOW);
}
} else {
digitalWrite(LED_RED_PIN, HIGH);
digitalWrite(LED_GREEN_PIN, LOW);
}
delay(500);
}
}
void taskTeras(void* parameter) {
unsigned long alarmStartTime = 0;
bool alarmActive = false;
while (true) {
if (systemEnabled) {
int ir2Status = digitalRead(IR_SENSOR_PIN_2);
if (ir2Status == LOW && !alarmActive) { // Jika ada gerakan dan alarm belum
aktif
Serial.println("Gerakan terdeteksi! Memulai alarm sirine...");
alarmStartTime = millis();
alarmActive = true;
}
if (alarmActive) {
if (millis() - alarmStartTime <= 5000) {
ledcWriteTone(BUZZER_PIN, 1000);
delay(300);
ledcWriteTone(BUZZER_PIN, 500);
delay(300);
} else {
ledcWriteTone(BUZZER_PIN, 0);
alarmActive = false;
Serial.println("Alarm selesai.");
}
} else {
ledcWriteTone(BUZZER_PIN, 0);
}
} else {
ledcWriteTone(BUZZER_PIN, 0);
}
delay(500);
}
}