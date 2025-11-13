#include "esp_camera.h"
#include <WiFi.h>
#include "esp_timer.h"
#include "img_converters.h"
#include "Arduino.h"
#include "fb_gfx.h"
#include "soc/soc.h"            
 #include "soc/rtc_cntl_reg.h"    
#include "esp_http_server.h"
#include <ESP32Servo.h>
//WiFi常量定义
const char* ssid = "HONOR Play4T Pro";
const char* password = "00000000";

#define PART_BOUNDARY "123456789000000000000987654321"
// 流式传输数据的分界点

#define CAMERA_MODEL_AI_THINKER  // 定义摄像头类型
//#define CAMERA_MODEL_M5STACK_PSRAM
//#define CAMERA_MODEL_M5STACK_WITHOUT_PSRAM
//#define CAMERA_MODEL_M5STACK_PSRAM_B
//#define CAMERA_MODEL_WROVER_KIT

#if defined(CAMERA_MODEL_WROVER_KIT) //摄像头引脚定义
  #define PWDN_GPIO_NUM    -1
  #define RESET_GPIO_NUM   -1
  #define XCLK_GPIO_NUM    21
  #define SIOD_GPIO_NUM    26
  #define SIOC_GPIO_NUM    27
  
  #define Y9_GPIO_NUM      35
  #define Y8_GPIO_NUM      34
  #define Y7_GPIO_NUM      39
  #define Y6_GPIO_NUM      36
  #define Y5_GPIO_NUM      19
  #define Y4_GPIO_NUM      18
  #define Y3_GPIO_NUM       5
  #define Y2_GPIO_NUM       4
  #define VSYNC_GPIO_NUM   25
  #define HREF_GPIO_NUM    23
  #define PCLK_GPIO_NUM    22

#elif defined(CAMERA_MODEL_M5STACK_PSRAM)
  #define PWDN_GPIO_NUM     -1
  #define RESET_GPIO_NUM    15
  #define XCLK_GPIO_NUM     27
  #define SIOD_GPIO_NUM     25
  #define SIOC_GPIO_NUM     23
  
  #define Y9_GPIO_NUM       19
  #define Y8_GPIO_NUM       36
  #define Y7_GPIO_NUM       18
  #define Y6_GPIO_NUM       39
  #define Y5_GPIO_NUM        5
  #define Y4_GPIO_NUM       34
  #define Y3_GPIO_NUM       35
  #define Y2_GPIO_NUM       32
  #define VSYNC_GPIO_NUM    22
  #define HREF_GPIO_NUM     26
  #define PCLK_GPIO_NUM     21

#elif defined(CAMERA_MODEL_M5STACK_WITHOUT_PSRAM)
  #define PWDN_GPIO_NUM     -1
  #define RESET_GPIO_NUM    15
  #define XCLK_GPIO_NUM     27
  #define SIOD_GPIO_NUM     25
  #define SIOC_GPIO_NUM     23
  
  #define Y9_GPIO_NUM       19
  #define Y8_GPIO_NUM       36
  #define Y7_GPIO_NUM       18
  #define Y6_GPIO_NUM       39
  #define Y5_GPIO_NUM        5
  #define Y4_GPIO_NUM       34
  #define Y3_GPIO_NUM       35
  #define Y2_GPIO_NUM       17
  #define VSYNC_GPIO_NUM    22
  #define HREF_GPIO_NUM     26
  #define PCLK_GPIO_NUM     21

#elif defined(CAMERA_MODEL_AI_THINKER)
  #define PWDN_GPIO_NUM     32
  #define RESET_GPIO_NUM    -1
  #define XCLK_GPIO_NUM      0
  #define SIOD_GPIO_NUM     26
  #define SIOC_GPIO_NUM     27
  
  #define Y9_GPIO_NUM       35
  #define Y8_GPIO_NUM       34
  #define Y7_GPIO_NUM       39
  #define Y6_GPIO_NUM       36
  #define Y5_GPIO_NUM       21
  #define Y4_GPIO_NUM       19
  #define Y3_GPIO_NUM       18
  #define Y2_GPIO_NUM        5
  #define VSYNC_GPIO_NUM    25
  #define HREF_GPIO_NUM     23
  #define PCLK_GPIO_NUM     22

#elif defined(CAMERA_MODEL_M5STACK_PSRAM_B)
  #define PWDN_GPIO_NUM     -1
  #define RESET_GPIO_NUM    15
  #define XCLK_GPIO_NUM     27
  #define SIOD_GPIO_NUM     22
  #define SIOC_GPIO_NUM     23
  
  #define Y9_GPIO_NUM       19
  #define Y8_GPIO_NUM       36
  #define Y7_GPIO_NUM       18
  #define Y6_GPIO_NUM       39
  #define Y5_GPIO_NUM        5
  #define Y4_GPIO_NUM       34
  #define Y3_GPIO_NUM       35
  #define Y2_GPIO_NUM       32
  #define VSYNC_GPIO_NUM    25
  #define HREF_GPIO_NUM     26
  #define PCLK_GPIO_NUM     21

#else
  #error "Camera model not selected"
#endif

#define SERVO_1      14
#define SERVO_2      15

#define SERVO_STEP   5

Servo servoN1;
Servo servoN2;
Servo servo1;
Servo servo2;

int servo1Pos = 0;
int servo2Pos = 0;

static const char* _STREAM_CONTENT_TYPE = "multipart/x-mixed-replace;boundary=" PART_BOUNDARY;
static const char* _STREAM_BOUNDARY = "\r\n--" PART_BOUNDARY "\r\n";
static const char* _STREAM_PART = "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

httpd_handle_t camera_httpd = NULL;
httpd_handle_t stream_httpd = NULL;

// 声明一个常量字符数组 INDEX_HTML，将HTML代码保存在其中
// 使用PROGMEM指定将该常量保存在程序存储器中，而不是RAM中
// 使用R"rawliteral"将HTML代码的多行字符串括在两个标识符之间，以避免必须在每行末尾使用转义符号
static const char PROGMEM INDEX_HTML[] = R"rawliteral(
<html>
  <head>
    <title>ESP32-CAM Robot</title>
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <style>
      // 样式定义，包括字体，对齐方式，按钮样式等
    </style>
  </head>
  <body>
    <h1>ESP32-CAM Pan and Tilt</h1>
    <img src="" id="photo" > // 一个空的img元素，其中id为“photo”
    <table>
      // 表格中包含向上、向左、向右和向下的按钮
      // 每个按钮的onmousedown和ontouchstart事件都会触发toggleCheckbox()函数
    </table>
   <script>
   function toggleCheckbox(x) {
     // 创建一个新的XMLHttpRequest对象
     var xhr = new XMLHttpRequest();
     // 打开一个GET请求并将go参数设置为指定的值（up，down，left或right）
     xhr.open("GET", "/action?go=" + x, true);
     // 发送请求
     xhr.send();
   }
   // 当页面加载时，将img元素的src属性设置为ESP32-CAM的视频流地址
   window.onload = document.getElementById("photo").src = window.location.href.slice(0, -1) + ":81/stream";
  </script>
  </body>
</html>
)rawliteral";
static esp_err_t index_handler(httpd_req_t *req){
  httpd_resp_set_type(req, "text/html");
  return httpd_resp_send(req, (const char *)INDEX_HTML, strlen(INDEX_HTML));
}

static esp_err_t stream_handler(httpd_req_t *req){

  // 定义变量
  camera_fb_t * fb = NULL; // 用于保存相机拍摄到的图像
  esp_err_t res = ESP_OK; // 用于保存函数执行结果的变量
  size_t _jpg_buf_len = 0; // 用于保存 jpg 格式图像的长度
  uint8_t * _jpg_buf = NULL; // 用于保存 jpg 格式图像数据
  char * part_buf[64]; // 用于保存 HTTP 分块编码的字符数组

  // 设置 HTTP 响应类型为流类型
  res = httpd_resp_set_type(req, _STREAM_CONTENT_TYPE);
  if(res != ESP_OK){
    return res;
  }

  // 无限循环，直到出现错误
  while(true){
    // 获取相机拍摄的图像
    fb = esp_camera_fb_get();
    if (!fb) {
      Serial.println("Camera capture failed"); // 如果拍摄失败，则打印错误信息
      res = ESP_FAIL; // 并将 res 设置为失败
    } else {
      if(fb->width > 400){
        if(fb->format != PIXFORMAT_JPEG){
          // 如果图像宽度大于 400，且不是 jpg 格式，则将其转换为 jpg 格式
          bool jpeg_converted = frame2jpg(fb, 80, &_jpg_buf, &_jpg_buf_len);
          esp_camera_fb_return(fb);
          fb = NULL;
          if(!jpeg_converted){
            Serial.println("JPEG compression failed"); // 如果转换失败，则打印错误信息
            res = ESP_FAIL; // 并将 res 设置为失败
          }
        } else {
          // 如果图像宽度大于 400，且已经是 jpg 格式，则直接使用该图像
          _jpg_buf_len = fb->len;
          _jpg_buf = fb->buf;
        }
      }
    }
    if(res == ESP_OK){
      // 发送 HTTP 分块编码的头部信息
      size_t hlen = snprintf((char *)part_buf, 64, _STREAM_PART, _jpg_buf_len);
      res = httpd_resp_send_chunk(req, (const char *)part_buf, hlen);
    }
    if(res == ESP_OK){
      // 发送 jpg 格式图像数据
      res = httpd_resp_send_chunk(req, (const char *)_jpg_buf, _jpg_buf_len);
    }
    if(res == ESP_OK){
      // 发送 HTTP 分块编码的尾部信息
      res = httpd_resp_send_chunk(req, _STREAM_BOUNDARY, strlen(_STREAM_BOUNDARY));
    }
    if(fb){
      esp_camera_fb_return(fb); // 释放相机拍摄的图像内存
      fb = NULL;
      _jpg_buf = NULL;
    } else if(_jpg_buf){
      free(_jpg_buf); // 释放 jpg 格式图像内存
      _jpg_buf = NULL;
    }
    if(res != ESP_OK){
      break; // 如果出现错误，则跳出循环
    }
    //Serial.printf("MJPG: %uB\n",(uint32_t)(_jpg_buf_len));
  }
  return res;
}

static esp_err_t cmd_handler(httpd_req_t *req){
  char*  buf;
  size_t buf_len;
  char variable[32] = {0,};
  
  buf_len = httpd_req_get_url_query_len(req) + 1;
  if (buf_len > 1) {
    buf = (char*)malloc(buf_len);
    if(!buf){
      httpd_resp_send_500(req);
      return ESP_FAIL;
    }
    if (httpd_req_get_url_query_str(req, buf, buf_len) == ESP_OK) {
      if (httpd_query_key_value(buf, "go", variable, sizeof(variable)) == ESP_OK) {
      } else {
        free(buf);
        httpd_resp_send_404(req);
        return ESP_FAIL;
      }
    } else {
      free(buf);
      httpd_resp_send_404(req);
      return ESP_FAIL;
    }
    free(buf);
  } else {
    httpd_resp_send_404(req);
    return ESP_FAIL;
  }

  sensor_t * s = esp_camera_sensor_get();
  //flip the camera vertically
  //s->set_vflip(s, 1);          // 0 = disable , 1 = enable
  // mirror effect
  //s->set_hmirror(s, 1);          // 0 = disable , 1 = enable

  int res = 0;
  
  if(!strcmp(variable, "up")) {
    if(servo1Pos <= 170) {
      servo1Pos += 10;
      servo1.write(servo1Pos);
    }
    Serial.println(servo1Pos);
    Serial.println("Up");
  }
  else if(!strcmp(variable, "left")) {
    if(servo2Pos <= 170) {
      servo2Pos += 10;
      servo2.write(servo2Pos);
    }
    Serial.println(servo2Pos);
    Serial.println("Left");
  }
  else if(!strcmp(variable, "right")) {
    if(servo2Pos >= 10) {
      servo2Pos -= 10;
      servo2.write(servo2Pos);
    }
    Serial.println(servo2Pos);
    Serial.println("Right");
  }
  else if(!strcmp(variable, "down")) {
    if(servo1Pos >= 10) {
      servo1Pos -= 10;
      servo1.write(servo1Pos);
    }
    Serial.println(servo1Pos);
    Serial.println("Down");
  }
  else {
    res = -1;
  }

  if(res){
    return httpd_resp_send_500(req);
  }

  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
  return httpd_resp_send(req, NULL, 0);
}

void startCameraServer(){
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.server_port = 80;
  httpd_uri_t index_uri = {
    .uri       = "/",
    .method    = HTTP_GET,
    .handler   = index_handler,
    .user_ctx  = NULL
  };

  httpd_uri_t cmd_uri = {
    .uri       = "/action",
    .method    = HTTP_GET,
    .handler   = cmd_handler,
    .user_ctx  = NULL
  };
  httpd_uri_t stream_uri = {
    .uri       = "/stream",
    .method    = HTTP_GET,
    .handler   = stream_handler,
    .user_ctx  = NULL
  };
  if (httpd_start(&camera_httpd, &config) == ESP_OK) {
    httpd_register_uri_handler(camera_httpd, &index_uri);
    httpd_register_uri_handler(camera_httpd, &cmd_uri);
  }
  config.server_port += 1;
  config.ctrl_port += 1;
  if (httpd_start(&stream_httpd, &config) == ESP_OK) {
    httpd_register_uri_handler(stream_httpd, &stream_uri);
  }
}

void setup() {
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0); // 禁用断电检测器

  // 配置两个50 Hz的舵机对象
  servo1.setPeriodHertz(50);
  servo2.setPeriodHertz(50);

  // 将两个附加到相应的引脚上
  servoN1.attach(2, 1000, 2000); 
  servoN2.attach(13, 1000, 2000); 
  servo1.attach(SERVO_1, 1000, 2000); pin
  servo2.attach(SERVO_2, 1000, 2000); 

  // 将舵机定位到其初始位置
  servo1.write(servo1Pos); // set the initial position for servo1
  servo2.write(servo2Pos); // set the initial position for servo2

  // 初始化串口通信
  Serial.begin(115200);
  Serial.setDebugOutput(false);

  // 配置摄像头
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
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;

  if (psramFound()) { // 检查是否有PSRAM
    config.frame_size = FRAMESIZE_VGA; // VGA 分辨率
    config.jpeg_quality = 10; // jpeg 压缩质量
    config.fb_count = 2; // 分配2帧缓冲区
  } else {
    config.frame_size = FRAMESIZE_SVGA; // SVGA 分辨率
    config.jpeg_quality = 12; // jpeg 压缩质量
    config.fb_count = 1; // 分配1帧缓冲区
  }

  // 初始化摄像头
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed with error 0x%x", err);
    return;
  }

  // 初始化Wi-Fi并连接
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) { // 等待连接成功
    delay(500);
    Serial.print(".");
 
  }
  Serial.println("");
  Serial.println("WiFi connected");
  
  Serial.print("Camera Stream Ready! Go to: http://");
  Serial.println(WiFi.localIP());
  
  // Start streaming web server
  startCameraServer();
}

void loop() {
  
}





3.Esp8266程序

#include <Arduino.h>
#if defined(ESP32) || defined(PICO_RP2040)
#include <WiFi.h>
#elif defined(ESP8266)
#include <ESP8266WiFi.h>
#else

#endif
//WiFi与Email 设置
#include <ESP_Mail_Client.h>
// 王类库*********
#include  <ESP8266WiFiMulti.h>   //  ESP8266WiFiMulti库
#include  <ESP8266WebServer.h>   //  ESP8266WebServer库
#include  <SPI.h>                // Only needed for Arduino 1.6.5 and earlier
//#include  "SSD1306Spi.h"
//#include  <Adafruit_Sensor.h>
#include  <DHT.h>

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
//**************

#define WiFi_SSID "HONOR Play4T Pro"
#define WiFi_PASSWORD "00000000"
//qq邮箱接入口和端口
#define SMTP_HOST "smtp.qq.com"
#define SMTP_PORT esp_mail_smtp_port_465

/* The log in credentials */
#define AUTHOR_EMAIL "1609633893@qq.com"
#define AUTHOR_PASSWORD "nqnkwdywhhfmhiab"
/* Declare the global used SMTPSession object for SMTP transport */

//王类define*******************
#define buttonPin D3            // 按钮引脚D3
#define beeppin   D6            // 按钮引脚D3
#define DHTPIN    D5            // Digital pin connected to the DHT sensor
#define DHTTYPE   DHT11     // DHT 11

#define SCREEN_WIDTH 128 // oled 长和宽
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);    //128*64像素，逐行式

ESP8266WiFiMulti WiFiMulti;     // 建立ESP8266WiFiMulti对象,对象名称是'WiFiMulti'
 
ESP8266WebServer esp8266_server(80);// 建立网络服务器对象，该对象用于响应HTTP请求。监听端口（80） 
bool  pinState;                      // 存储引脚状态用变量
int   ad_co  = 0;
float ad_co_f = 0;
float ad_co_bj = 2.2;
String sendHTML(bool buttonState);
void handleNotFound();
void handleRoot();
void drawFontFaceDemo();
void handleADD() ;
void handleDEC() ;
void beep_set(uint8_t duty,uint32_t hz,uint8_t beep_pin);
void handleBEEP_OFF();
void drawdata();

DHT dht(DHTPIN, DHTTYPE);

float t = 0.0;
float h = 0.0;
const long interval = 700; 
SMTPSession smtp;

//人体红外设置
int PIR_sensor = 12;    //PIR OUTPUT端口 D6 GPIO12
int LED = 2;           //LED端口 D4  GPIO2
int val = 0; 




void smtpCallback(SMTP_Status status);

#if defined(Arduino_RASPBERRY_PI_PICO_W)
WiFiMulti multi;
#endif

void setup()
{
  pinMode(PIR_sensor, INPUT);   //配置红外输入口
  pinMode(LED, OUTPUT);         //配置led
  pinMode(13, OUTPUT);     //配置电机
  digitalWrite(13, LOW);  		
  Serial.begin(115200);

  #if defined(Arduino_ARCH_SAMD)
  while (!Serial)
    ;
  Serial.println();
  Serial.println("**** Custom built WiFiNINA firmware need to be installed.****\nTo install firmware, read the instruction here, https://github.com/mobizt/ESP-Mail-Client#install-custom-built-WiFinina-firmware");

  #endif

  Serial.println();

  #if defined(Arduino_RASPBERRY_PI_PICO_W)
  multi.addAP(WiFi_SSID, WiFi_PASSWORD);
  multi.run();
  #else
  WiFi.begin(WiFi_SSID, WiFi_PASSWORD);
  #endif

  Serial.print("Connecting to Wi-Fi");
  unsigned long ms = millis();
  while (WiFi.status() != WL_CONNECTED)
  {
    Serial.print(".");
    delay(300);
  #if defined(Arduino_RASPBERRY_PI_PICO_W)
    if (millis() - ms > 10000)
      break;
  #endif
  }
  Serial.println();
  Serial.print("Connected with IP: ");
  Serial.println(WiFi.localIP());
  Serial.println();

  MailClient.networkReconnect(true);

  
  #if defined(Arduino_RASPBERRY_PI_PICO_W)
  MailClient.clearAP();
  MailClient.addAP(WiFi_SSID, WiFi_PASSWORD);
  #endif
  
  //*王类初始化*********
if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C))    // 扫描OLED的地址，默认0x3c
{
  Serial.println(F("SSD1306 allocation failed"));
  for(;;);
  }
  delay(200);
  display.clearDisplay();    //  清屏
  display.setTextColor(WHITE);  //开像素点发光
  
  pinMode(LED_BUILTIN, OUTPUT); //设置内置LED引脚为输出模式以便控制LED
  digitalWrite(LED_BUILTIN,!digitalRead(LED_BUILTIN));// 改变LED的点亮或者熄灭状态

  pinMode(buttonPin, INPUT_PULLUP); // 将按键引脚设置为输入上拉模式

  String ipaddr= WiFi.localIP().toString().c_str();
  display.clearDisplay();
  display.setTextSize(1);
   display.setCursor(0,0);
  display.print("Please connect:");  
  display.print(ipaddr);  
  display.display();
  delay(2000);

  esp8266_server.begin();                  
  esp8266_server.on("/", handleRoot);      
  esp8266_server.on("/ADD", HTTP_POST, handleADD);  // 设置处理LED控制请求的函数'handleLED'
  esp8266_server.on("/DEC", HTTP_POST, handleDEC);  // 设置处理LED控制请求的函数'handleLED'
  esp8266_server.on("/BEEP_OFF", HTTP_POST, handleBEEP_OFF);  // 设置处理LED控制请求的函数'handleLED'
  esp8266_server.onNotFound(handleNotFound);        
 

  Serial.println("HTTP esp8266_server started");//  告知使用者ESP8266网络服务功能已经启动

  //***************

}
void sending_email(){
  smtp.debug(1);

  /* Set the callback function to get the sending results */
  smtp.callback(smtpCallback);
  ESP_Mail_Session session;

  /* Set the session config */
  session.server.host_name = SMTP_HOST;
  session.server.port = SMTP_PORT;
  session.login.email = AUTHOR_EMAIL;
  session.login.password = AUTHOR_PASSWORD;

  session.login.user_domain = F("mydomain.net");

  /*设置ntp*/
  session.time.ntp_server = F("pool.ntp.org,time.nist.gov");
  session.time.gmt_offset = 3;
  session.time.day_light_offset = 0;

  /* 声明消息类型 */
  SMTP_Message message;
  message.sender.name = F("ESP Mail");
  message.sender.email = AUTHOR_EMAIL;
  message.subject = F("WARNING11");
  message.addRecipient(F("Admin"), F("1609633893@qq.com"));
  String htmlMsg = "<p>SOMEONE IN YOUR ROOM.</p><p>The message was sent via ESP device.</p>";
  //String htmlMsg = "<p>This is the <span style=\"color:#ff0000;\">html text</span> message.</p><p>The message was sent via ESP device.</p>";
  message.html.content = htmlMsg;

  message.html.charSet = F("us-ascii");

  
  message.html.transfer_encoding = Content_Transfer_Encoding::enc_7bit;

 
  message.priority = esp_mail_smtp_priority::esp_mail_smtp_priority_low;

  message.addHeader(F("Message-ID: <abcde.fghij@gmail.com>"));

  /*  链接smpt服务器*/
  if (!smtp.connect(&session /* session credentials */))
    return;

  /* Start sending Email and close the session 发送邮件，失败就返回错误原因*/
  
  if (!MailClient.sendMail(&smtp, &message))
    Serial.println("Error sending Email, " + smtp.errorReason());

}
void loop()//循环程序
{
  Serial.println("looping");
    val = digitalRead(PIR_sensor);    //读取PIR端口值，只有0或者1
  delay(2000);  //延迟2s
  if (val == HIGH)// 如果读取到的高电平值，表示感应到人，
  {
    digitalWrite(LED,HIGH); 
    Serial.println("detect human!!!!");
    digitalWrite(13, HIGH);   
    sending_email();
    while(1){
      
      wang();
    }
  }
  else
  {
    digitalWrite(LED,LOW);
    wang();
       //等于0 表示没有感应到人
  }
}

/* 返回邮件状态 */
void smtpCallback(SMTP_Status status)
{
  /* 打印当前状态 */
  Serial.println(status.info());

  /* 打印发送状态 */
  if (status.success())
  {
   Serial port
    ESP32 and ESP8266.
   

    Serial.println("----------------");
    ESP_MAIL_PRINTF("Message sent success: %d\n", status.completedCount());
    ESP_MAIL_PRINTF("Message sent failed: %d\n", status.failedCount());
    Serial.println("----------------\n");

    for (size_t i = 0; i < smtp.sendingResult.size(); i++)
    {
      /* Get the result item */
      SMTP_Result result = smtp.sendingResult.getItem(i);
      time_t ts = (time_t)result.timestamp;

      ESP_MAIL_PRINTF("Message No: %d\n", i + 1);
      ESP_MAIL_PRINTF("Status: %s\n", result.completed ? "success" : "failed");
      ESP_MAIL_PRINTF("Date/Time: %s\n", asctime(localtime(&ts)));
      ESP_MAIL_PRINTF("Recipient: %s\n", result.recipients.c_str());
      ESP_MAIL_PRINTF("Subject: %s\n", result.subject.c_str());
    }
    Serial.println("----------------\n");

    //清楚缓存
    smtp.sendingResult.clear();
  }
}

void handleRoot() {   //处理网站目录“/”的访问请求 
  esp8266_server.send(200, "text/html", sendHTML(pinState));  
}

/*
建立用于发送给客户端浏览器的HTML代码。此代码将会每隔5秒刷新页面。
通过页面刷新，引脚的最新状态也会显示于页面中
*/
String sendHTML(bool buttonState){
  
  char mystr[50] = "";

  String htmlCode = "<!DOCTYPE html> <html>\n";
  htmlCode +="<head><meta http-equiv='refresh' content='2'/>\n";
  htmlCode +="<meta charset=\"UTF-8\">\n";
  htmlCode +="<title>ESP8266 Butoon State</title>\n";
  htmlCode +="<style>html { font-family: Helvetica; display: inline-block; margin: 0px auto; text-align: center;}\n";
  htmlCode +="body{margin-top: 50px;} h1 {color: #444444;margin: 50px auto 30px;} h3 {color: #444444;margin-bottom: 50px;}\n";

  htmlCode +="</style>\n";
  htmlCode +="</head>\n";
  htmlCode +="<body>\n";
  htmlCode +="<h1>基于WiFi的CO检测</h1>\n";

  htmlCode +="<p>";  
  sprintf(mystr,"CO报警值:%.2f ",ad_co_bj);
  htmlCode += mystr;
  htmlCode +=" </p>\n"; 

  htmlCode +="<form action=\"/ADD\" method=\"POST\"><input type=\"submit\" value=\"报警值增加\"></form>";

  htmlCode +="<p>";  
  sprintf(mystr," ");
  htmlCode += mystr;
  htmlCode +=" </p>\n";  

  htmlCode +="<form action=\"/DEC\" method=\"POST\"><input type=\"submit\" value=\"报警值减少\"></form>";

  htmlCode +="<p>";  
  sprintf(mystr," ");
  htmlCode += mystr;
  htmlCode +=" </p>\n";  

  htmlCode +="<form action=\"/BEEP_OFF\" method=\"POST\"><input type=\"submit\" value=\"取 消 报 警\"></form>";

  htmlCode +="<p>";  
  sprintf(mystr,"温度:%.2f ",t);
  htmlCode += mystr;
  htmlCode +=" </p>\n"; 

  htmlCode +="<p>";  
  sprintf(mystr,"湿度:%.2f ",h);
  htmlCode += mystr;
  htmlCode +=" </p>\n"; 

  htmlCode +="<p>";  
  sprintf(mystr,"CO浓度:%.2f ",ad_co_f);
  htmlCode += mystr;
  htmlCode +=" </p>\n";   

  htmlCode +="</body>\n";
  htmlCode +="</html>\n";
  
  return htmlCode;
}

// 设置处理404情况的函数'handleNotFound'
void handleNotFound(){                                        // 当浏览器请求的网络资源无法在服务器找到时，
  esp8266_server.send(404, "text/plain", "404: Not found");   // NodeMCU将调用此函数。
}

void drawFontFaceDemo() {
  // Font Demo1
  // create more fonts at http://oleddisplay.squix.ch/
  display.clearDisplay();
  //display.setTextAlignment(TEXT_ALIGN_LEFT);
  //display.setFont(ArialMT_Plain_16);
  display.setTextSize(1);  // 字体
  display.setCursor(0,0);  //显示位置在第一行第一个
  display.print("Please set up WiFi:");  
  display.print("X80");
  display.print("Zz29");
  display.print("op");
}

void drawdata() {
  // Font Demo1
  // create more fonts at http://oleddisplay.squix.ch/
  display.clearDisplay();
  char mystr[20] = "";
  //display.setTextAlignment(TEXT_ALIGN_LEFT);
  //display.setFont(ArialMT_Plain_16);
  display.setTextSize(1);  // 字体
  display.setCursor(0,0);  //显示位置在第一行第一个
  display.print("Co alarm: ");  
  sprintf(mystr,"%.2f",ad_co_bj);
  display.print(mystr);

  display.setCursor(0,16);  
  display.print("Co current: ");  
  sprintf(mystr,"%.2f",ad_co_f);
  display.print( mystr);
  display.setCursor(0,32);  //显示位置在第一行第一个
  display.print("humidity:");
  sprintf(mystr,"%.2f",h);
  display.print(mystr);
  display.setCursor(0,48);  //显示位置在第一行第一
  display.print( "temperature:");
  sprintf(mystr,"%.2f",t);
  display.print(mystr);

  //display.drawString(0, 48, (const char *)WiFi.localIP());
}

//处理LED控制请求的函数'handleLED'
void handleADD() {      
   if(ad_co_bj >=3.2)
   {
      ad_co_bj = 3.2;  
      esp8266_server.sendHeader("Location","/");          // 跳转回页面根目录
      esp8266_server.send(303);                           // 发送Http相应代码303 跳转          
      return;
   }                    
   ad_co_bj = ad_co_bj + 0.1;
    esp8266_server.sendHeader("Location","/");          // 跳转回页面根目录
    esp8266_server.send(303);                           // 发送Http相应代码303 跳转      
}

//处理LED控制请求的函数'handleLED'
void handleDEC() {     
   if(ad_co_bj <=0)
   {
      ad_co_bj = 0; 
      esp8266_server.sendHeader("Location","/");          // 跳转回页面根目录
      esp8266_server.send(303);                           // 发送Http相应代码303 跳转       
      return; 
   }                     
   ad_co_bj = ad_co_bj - 0.1;
      esp8266_server.sendHeader("Location","/");          // 跳转回页面根目录
      esp8266_server.send(303);                           // 发送Http相应代码303 跳转      
}

//处理LED控制请求的函数'handleLED'
void handleBEEP_OFF() {     
      beep_set(255,1000,beeppin);      //turn off beep
      ad_co_bj = ad_co_f + 0.2;
      esp8266_server.sendHeader("Location","/");          // 跳转回页面根目录
      esp8266_server.send(303);                           // 发送Http相应代码303 跳转      
}
void beep_set(uint8_t duty,uint32_t hz,uint8_t beep_pin)
{
  analogWriteFreq(hz);  //设置频率  100=40000hz
  analogWrite(beep_pin,duty);
}

void wang(){

   esp8266_server.handleClient();     // 处理http服务器访问
   pinState = digitalRead(buttonPin); // 获取引脚状态
  
    if(pinState)
    {}
    else
    {
      String ipaddr= WiFi.localIP().toString().c_str();
      display.clearDisplay();
      //display.setTextAlignment(TEXT_ALIGN_LEFT);
      //display.setFont(ArialMT_Plain_16);
      display.setTextSize(1);  // 字体
      display.setCursor(0,0);  //显示位置在第一行第一个
       display.print("Please connect:");  
       display.print(ipaddr);  
      display.display();
    }
   unsigned long currentMillis = millis();
   if (currentMillis - previousMillis >= interval) {
      previousMillis = currentMillis;
    float newT = dht.readTemperature();
  
    if (isnan(newT)) {
      //Serial.println("Failed to read from DHT sensor!");
    }
    else {
      t = newT;

    }
    // 读取数值
    float newH = dht.readHumidity();
    // 如果未检测到人 ，改变数值
    if (isnan(newH)) {
      //Serial.println("Failed to read from DHT sensor!");
    }
    else {
      h = newH;
     // Serial.println(h);
    }
    ad_co = analogRead(A0);            // 获取模拟值
    ad_co_f = ad_co * (3.3/1024);
    if(ad_co_f>=ad_co_bj)
    {
        beep_set(122,2000,beeppin);          }
    //Serial.print("co:");Serial.println(ad_co_f);
    drawdata();
    display.display();  }} 
