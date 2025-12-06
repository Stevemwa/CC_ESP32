#include "esp_camera.h"
#include "Arduino.h"
#include "FS.h"
#include "SD_MMC.h"
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"
#include "driver/rtc_io.h"

#define PICTURE_COUNT_FILE "/img_count.txt"

// CAMERA PINS (AI-Thinker)
#define PWDN_GPIO_NUM 32
#define RESET_GPIO_NUM -1
#define XCLK_GPIO_NUM 0
#define SIOD_GPIO_NUM 26
#define SIOC_GPIO_NUM 27
#define Y9_GPIO_NUM 35
#define Y8_GPIO_NUM 34
#define Y7_GPIO_NUM 39
#define Y6_GPIO_NUM 36
#define Y5_GPIO_NUM 21
#define Y4_GPIO_NUM 19
#define Y3_GPIO_NUM 18
#define Y2_GPIO_NUM 5
#define VSYNC_GPIO_NUM 25
#define HREF_GPIO_NUM 23
#define PCLK_GPIO_NUM 22

int pictureNumber = 0;

// ------------------- FILE SYSTEM FUNCTIONS ------------------

int readPictureNumber() {
  if (!SD_MMC.exists(PICTURE_COUNT_FILE)) {
    Serial.println("Count file missing. Using 0.");
    return 0;
  }

  File file = SD_MMC.open(PICTURE_COUNT_FILE, FILE_READ);
  if (!file) {
    Serial.println("Failed to open count file.");
    return 0;
  }

  int number = file.readStringUntil('\n').toInt();
  file.close();
  return number;
}

void writePictureNumber(int number) {
  File file = SD_MMC.open(PICTURE_COUNT_FILE, FILE_WRITE);
  if (!file) {
    Serial.println("Failed to write count file!");
    return;
  }
  file.println(number);
  file.close();
}

// ------------------- CAMERA SETUP FUNCTION ------------------

bool initCamera() {
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;

  if (psramFound()) {
    config.frame_size = FRAMESIZE_UXGA;
    config.jpeg_quality = 10;
    config.fb_count = 2;
  } else {
    config.frame_size = FRAMESIZE_SVGA;
    config.jpeg_quality = 12;
    config.fb_count = 1;
  }

  return esp_camera_init(&config) == ESP_OK;
}

// ------------------- SAVE IMAGE FUNCTION ------------------

bool saveImage(camera_fb_t *fb, int number) {
  String path = "/camera/picture" + String(number) + ".jpg";

  File file = SD_MMC.open(path, FILE_WRITE);
  if (!file) return false;

  file.write(fb->buf, fb->len);
  file.close();

  Serial.printf("Saved photo: %s\n", path.c_str());
  return true;
}

// ------------------- SETUP ------------------

void setup() {
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);
  Serial.begin(115200);

  if (!initCamera()) {
    Serial.println("Camera Init Failed!");
    return;
  }

  if (!SD_MMC.begin()) {
    Serial.println("SD mount failed!");
    return;
  }

  // Create camera folder if missing
  if (!SD_MMC.exists("/camera")) {
    SD_MMC.mkdir("/camera");
  }

  pictureNumber = readPictureNumber() + 1;

  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) {
    Serial.println("Capture failed!");
    return;
  }

  if (saveImage(fb, pictureNumber)) {
    writePictureNumber(pictureNumber);
  }

  esp_camera_fb_return(fb);

  delay(1000);
  esp_deep_sleep_start();
}

void loop() {}
