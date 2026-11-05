/*
 * door_alert.ino - ESP8266 (NodeMCU) part of the smart door lock.
 *
 * Watches 2 signal lines from the STM32 and sends a Gmail when one goes LOW:
 *   D7 (GPIO13) LOW -> intruder: more than 3 wrong attempts
 *   D5 (GPIO14) LOW -> panic PIN entered: silent alert
 *
 * Library: "ESP Mail Client" by Mobizt, v3.x (Library Manager).
 *   (v3 API: Session_Config, older examples use ESP_Mail_Session.)
 *
 * Credentials: copy secrets.example.h to secrets.h and fill it in.
 * secrets.h is in .gitignore so passwords never reach GitHub.
 */
#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP_Mail_Client.h>
#include "secrets.h"

#define SMTP_HOST      "smtp.gmail.com"
#define SMTP_PORT      465               /* SSL */

#define PIN_INTRUDER   13                /* D7 <- STM32 PB0 */
#define PIN_PANIC      14                /* D5 <- STM32 PB1 */
#define DEBOUNCE_MS    50
#define COOLDOWN_MS    30000UL           /* max 1 mail per 30 s per alert type */
#define SEND_TEST_MAIL_AT_BOOT 0         /* 1 = send a test mail after boot */

SMTPSession smtp;

struct AlertInput {
  uint8_t       pin;
  const char   *subject;
  const char   *body;
  int           lastLevel;
  unsigned long lastChange;
  unsigned long lastSent;
  bool          everSent;
};

AlertInput inputs[2] = {
  { PIN_INTRUDER,
    "CANH BAO: co nguoi co gang dot nhap!",
    "Khoa cua phat hien nhap sai mat khau/the qua 3 lan. "
    "He thong da tam khoa ban phim.",
    HIGH, 0, 0, false },
  { PIN_PANIC,
    "KHAN CAP: mat khau khan cap da duoc nhap",
    "Mat khau khan cap (panic) vua duoc nhap tai cua. "
    "Nguoi dung co the dang bi de doa. Cua da mo binh thuong.",
    HIGH, 0, 0, false },
};

static bool sendMail(const char *subject, const char *body)
{
  Session_Config config;
  config.server.host_name = SMTP_HOST;
  config.server.port      = SMTP_PORT;
  config.login.email      = AUTHOR_EMAIL;
  config.login.password   = AUTHOR_PASSWORD;   /* Gmail APP password */
  config.login.user_domain = "";
  config.time.ntp_server  = "pool.ntp.org,time.nist.gov";
  config.time.gmt_offset  = 7;                 /* Vietnam, UTC+7 */
  config.time.day_light_offset = 0;

  SMTP_Message message;
  message.sender.name  = "Khoa cua thong minh";
  message.sender.email = AUTHOR_EMAIL;
  message.subject      = subject;
  message.addRecipient("Chu nha", RECIPIENT_EMAIL);
  message.text.content = body;
  message.text.charSet = "utf-8";
  message.text.transfer_encoding = Content_Transfer_Encoding::enc_7bit;
  message.priority = esp_mail_smtp_priority::esp_mail_smtp_priority_high;

  if (!smtp.connect(&config)) {
    Serial.printf("SMTP connect failed: %s\n", smtp.errorReason().c_str());
    return false;
  }
  if (!MailClient.sendMail(&smtp, &message)) {   /* also closes the session */
    Serial.printf("Send failed: %s\n", smtp.errorReason().c_str());
    return false;
  }
  Serial.println("Mail sent.");
  return true;
}

static void connectWiFi()
{
  Serial.print("Connecting to WiFi");
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print('.');
    delay(300);
  }
  Serial.print("\nConnected, IP: ");
  Serial.println(WiFi.localIP());
}

void setup()
{
  Serial.begin(115200);
  /* Pull-ups: if the STM32 is unplugged the lines read HIGH (no false alarm) */
  for (auto &in : inputs)
    pinMode(in.pin, INPUT_PULLUP);

  connectWiFi();
  MailClient.networkReconnect(true);
  smtp.debug(0);

#if SEND_TEST_MAIL_AT_BOOT
  sendMail("Khoa cua: khoi dong", "ESP8266 da ket noi WiFi va san sang.");
#endif
}

void loop()
{
  unsigned long now = millis();

  if (WiFi.status() != WL_CONNECTED)
    connectWiFi();

  for (auto &in : inputs) {
    int level = digitalRead(in.pin);
    if (level != in.lastLevel && now - in.lastChange >= DEBOUNCE_MS) {
      in.lastChange = now;
      in.lastLevel  = level;

      /* Falling edge = STM32 started an alert pulse */
      if (level == LOW) {
        if (!in.everSent || now - in.lastSent >= COOLDOWN_MS) {
          Serial.printf("Alert on GPIO%d: %s\n", in.pin, in.subject);
          if (sendMail(in.subject, in.body)) {
            in.lastSent = now;
            in.everSent = true;
          }
        } else {
          Serial.println("Alert ignored (cooldown).");
        }
      }
    }
  }
}
