#include <ESP8266WiFi.h>
#include <Firebase_ESP_Client.h>
#include <WiFiUdp.h>
#include <NTPClient.h>
#include <ESP_Mail_Client.h>

// ====== Wi-Fi ======
#define WIFI_SSID "wifi_ssid"
#define WIFI_PASSWORD "wifi_pass"

// ====== Firebase ======
#define API_KEY "firebase_api_key"
#define DATABASE_URL "firebase_database_url"

// ====== Email SMTP ======
#define SMTP_HOST "smtp.gmail.com"
#define SMTP_PORT 465
#define AUTHOR_EMAIL "gmail_account"
#define AUTHOR_PASSWORD "gmail_generated_pass"

// ====== Email Recipients ======
const char* recipients[] = {
  "email1",
  "email2",
  "email3"
};
const int NUM_RECIPIENTS = sizeof(recipients) / sizeof(recipients[0]);

// ====== Firebase Globals ======
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

// ====== Time ======
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", 0, 60000); // UTC

// ====== Email Session ======
SMTPSession smtp;

// ====== Email Cooldown ======
bool emailSent = false;

// ====== Setup ======
void setup() {
  Serial.begin(115200);
  pinMode(A0, INPUT);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✅ WiFi connected.");

  timeClient.begin();

  // Firebase
  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;
  auth.user.email = "test@mail.com";
  auth.user.password = "frigider";
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);
  delay(2000);

  if (Firebase.ready()) {
    Serial.println("✅ Firebase is ready.");
  } else {
    Serial.println("❌ Firebase is NOT ready!");
  }

  // Email debugging
  smtp.debug(1);
}

// ====== Main Loop ======
void loop() {
  timeClient.update();
  int raw = analogRead(A0);
  float voltage = raw * (3.3 / 1023.0);

  String timestamp = getISOTime();
  String path = "/water-levels/" + timestamp;

  Serial.print("Sending to Firebase: ");
  Serial.print(path);
  Serial.print(" = ");
  Serial.print(voltage);
  Serial.println(" V");

  if (Firebase.RTDB.setFloat(&fbdo, path.c_str(), voltage)) {
    Serial.println("✔️ Firebase sent.");
  } else {
    Serial.println("❌ Firebase error: " + fbdo.errorReason());
  }

  // Alert logic
  if (raw > 500 && !emailSent) {
    sendEmail(voltage);
    emailSent = true;
  }

  // Reset flag only when water level drops below threshold
  if (emailSent && raw < 200) {
    emailSent = false;
    Serial.println("ℹ️ Water level normal. Email flag reset.");
  }

  delay(5000); // every 5 seconds
}

// ====== Get ISO Time ======
String getISOTime() {
  time_t raw = timeClient.getEpochTime();
  struct tm *tmStruct = gmtime(&raw);
  char buffer[25];
  sprintf(buffer, "%04d-%02d-%02dT%02d:%02d:%02dZ",
          tmStruct->tm_year + 1900,
          tmStruct->tm_mon + 1,
          tmStruct->tm_mday,
          tmStruct->tm_hour,
          tmStruct->tm_min,
          tmStruct->tm_sec);
  return String(buffer);
}

// ====== Send Email Alert ======
void sendEmail(float voltage) {
  ESP_Mail_Session session;
  session.server.host_name = SMTP_HOST;
  session.server.port = SMTP_PORT;
  session.login.email = AUTHOR_EMAIL;
  session.login.password = AUTHOR_PASSWORD;
  session.login.user_domain = "";

  SMTP_Message message;
  message.sender.name = "Water Level Monitor";
  message.sender.email = AUTHOR_EMAIL;
  message.subject = "🚨 ALERT: Water Level Critical!";
  message.text.charSet = "us-ascii";
  message.text.transfer_encoding = Content_Transfer_Encoding::enc_7bit;

  String body = "Warning!\n\nThe water level has exceeded the threshold.\nCurrent voltage reading: " + String(voltage, 2) + " V\n\n— ESP8266 NodeMCU";
  message.text.content = body.c_str();

  for (int i = 0; i < NUM_RECIPIENTS; i++) {
    message.addRecipient("User", recipients[i]);
  }

  if (!smtp.connect(&session)) {
    Serial.println("❌ Failed to connect to SMTP.");
    return;
  }

  if (!MailClient.sendMail(&smtp, &message)) {
    Serial.println("❌ Email failed: " + smtp.errorReason());
  } else {
    Serial.println("✅ Email alert sent!");
  }

  smtp.closeSession();
}
