# arduino-inspection-car

基于Arduino的智能巡检车毕业设计

###  所用硬件环境

此部分具体介绍了机器人上每个硬件所对接口分配，并具体简要阐述了所匹配的功能。本设计所用硬件模块如表2.1所示。

| **名称**          | **接口分配**                                              | **功能**                                                   |
| ----------------- | --------------------------------------------------------- | ---------------------------------------------------------- |
| MakeBlock主控板   | 端口3接编码电机1   端口4接编码电机2   端口6接超声波传感器 | 小车避障行进的主控板   用于控制超声波传感器和编码电机      |
| Esp8266 WiFi模块  | A0接气体传感器   D1、D2接OLED   D6 接人体红外传感器       | 作为小车实现邮件发送和温湿度控制的主控板。                 |
| Esp32-cam摄像模块 | GPIO 14 接舵机1   GPIO 13 接舵机2                         | 搭载摄像头的主控板，作为联网摄像头，并向浏览器传输视频流。 |
| 编码电机          | MakeBlock port3   MakeBlock port4                         | 可用pwm控制的电机，机器人前进方式                          |

| **名称**               | **接口分配**                         | **功能**                                                 |
| ---------------------- | ------------------------------------ | -------------------------------------------------------- |
| HC-SR501红外检测传感器 | Esp82166 GPIOD6                      | “人体红外检测功能，通过人体红外传感器检测人体。”[1]      |
| MQ-2气体传感器         | ESP8266 GPIO A0                      | 一氧化碳检测通过模拟输出来输出当前一氧化碳浓度。         |
| 0.96寸OLED屏           | ESP8266    SCL接GPIOD1   SDA接GPIOD2 | OLED显示屏用于显示一氧化碳浓度。                         |
| 继电器                 | ESP8266 GPIO A13                     | 用于切断电机电源，以实现检测到人体后，使机器人停止前进。 |

## 3.1避障功能设计

超声波避障是一种基于超声波传感器实现的避障系统。它可以通过测量声波的反射时间来计算物体与设备之间的距离，从而判断是否需要避障。系统由超声波传感器（触发器和接收器）、微控制器和执行机构（例如电机）组成。在操作中，”超声波传感器会向前发送一束声波，并在物体上反射回来，然后传感器会接收到反射声波并测量反射时间。通过计算反射时间和声波速度的差异，系统可以计算物体与传感器之间的距离。如果距离小于设定值，则系统将会执行避障程序”[3]。流程图如图3.1所示。

  

|      |                                                              |
| ---- | ------------------------------------------------------------ |
|      | ![wps](file:///C:/Users/15201/AppData/Local/Temp/msohtmlclip1/01/clip_image002.gif) |

声波避障采用MakeBlock实现，通过超声波模块判断距离，从而让电机向不同方向转，因两个电机有所区别，所以为实现同一转速要以不同动力标准供电。

超声波避障程序如图3.2所示。

图 3.2 基于mBlock图形化编程环境的超声波避障程序  

|      |                                                              |
| ---- | ------------------------------------------------------------ |
|      | ![img](file:///C:/Users/15201/AppData/Local/Temp/msohtmlclip1/01/clip_image004.jpg) |

 

## 3.2视频监控与云台操控功能

为了更好地实现对周围环境的监控和管理，”本研究增加了视频监控与云台操控功能，使机器人可以通过搭载的摄像头实时观察周围环境[，并通过云台进行精准调整和追踪目标。”[4]该功能提高机器人的监控效果本章将详细介绍该功能的具体实现原理和设计方案。视频监控程序设计流程图如图3.3所示。

  

|      |                                                              |
| ---- | ------------------------------------------------------------ |
|      | ![wps](file:///C:/Users/15201/AppData/Local/Temp/msohtmlclip1/01/clip_image006.gif) |

 

图 3.3视频监控程序设计流程图

### 3.2.1视频监控网页设计

“视频监控功能需要网页来展示esp32-cam捕获的视频流，同时需要按钮来控制云台角度的按钮”

图 3.4 视频监控网页功能设计示意图

网页设计关键代码如下。

​    //在第一行添加一个跨越三列的单元格，用于放置一个向上按钮

<tr><td colspan="3" align="center"><button class="button" onmousedown="toggleCheckbox('up');" ontouchstart="toggleCheckbox('up');">向上</button></td></tr>

​    //在第二行添加两个单元格，一个用于放置向左按钮，一个用于放置向右按钮

<tr><td align="center"><button class="button" onmousedown="toggleCheckbox('left');" ontouchstart="toggleCheckbox('left');">向左</button></td><td align="center"></td><td align="center"><button class="button" onmousedown="toggleCheckbox('right');" ontouchstart="toggleCheckbox('right');">向右</button></td></tr>

​    //在第三行添加一个跨越三列的单元格，用于放置一个向下按钮

<tr><td colspan="3" align="center"><button class="button" onmousedown="toggleCheckbox('down');" ontouchstart="toggleCheckbox('down');">向下</button></td></tr>                   

该网页的标题为“ESP32-CAM云台控制”，包括一个ID为“photo”的图像标签，用于显示相机的视频流。该网页还有一个表格，包括三行按钮，用于控制相机的云台。第一行有一个名为“上”的按钮，当按下按钮时调用toggleCheckbox()函数并传入参数“up”。第二行左侧是一个名为“左”的按钮，右侧是一个名为“右”的按钮。第三行有一个名为“下”的按钮，当按下按钮时调用toggleCheckbox()函数并传入参数“down”。toggleCheckbox()函数向ESP32-CAM微控制器发送HTTP GET请求，其中包含查询字符串参数“go”，指定移动的方向（“up”，“down”，“left”或“right”）。

最后，网页使用window.onload事件将图像标签的源设置为ESP32-CAM微控制器的流媒体服务器端口81。

### 3.2.2视频传输

网络视频监控是一种通过互联网连接和传输视频信号的监控系统。”它包括监控摄像头、网络传输设备和服务器等组成部分，可以实现远程视频监控和录像，方便使用者随时查看和管理监控区域”[6]。下文会介绍关键程序，包括WiFi连接、网页服务 、视频传输。

1.链接WiFi

通过WiFi.c中内置的函数来链接WiFi，代码如下：

WiFi.begin(ssid, password);//WiFi连接

  while (WiFi.status() != WL_CONNECTED) {//循环连接直到成功

​    delay(500);//延迟500毫秒

Serial.print(".");//串口调试用

 2.http数据传输服务

startCameraServer() 用于启动ESP32相机服务器并将其绑定到相应的HTTP请求处理器。该函数在以上代码片段中被调用。当函数被调用时，它首先初始化相机，然后为 HTTP 服务器配置参数（例如端口号、URI 等），最后启动 HTTP 服务器并注册 URI 处理程序。

if (httpd_start(&camera_httpd, &config) == ESP_OK) {

​    httpd_register_uri_handler(camera_httpd, &index_uri);//向服务器注册index_uri

​    httpd_register_uri_handler(camera_httpd, &cmd_uri);//cmd_uri请求的处理

  }

  //将config结构体中的服务器端口号和控制端口号分别加1

  config.server_port += 1;

  config.ctrl_port += 1;

  //如果启动流媒体服务器成功，则向服务器注册stream_uri请求的处理程序。

  if (httpd_start(&stream_httpd, &config) == ESP_OK) {

​    httpd_register_uri_handler(stream_httpd, &stream_uri)

此段代码启动了一个名为camera_httpd的HTTP服务器，并将URI处理程序index_uri和cmd_uri注册到该服务器上。这两个URI处理程序是用于处理Web页面上的不同请求的。接着启动另一个HTTP服务器。这次，新的HTTP服务器名为stream_httpd，并且它的URI处理程序被注册为stream_uri。

stream_uri处理程序是用于将视频流传输到Web页面上的。最终，如果启动stream_httpd服务器成功，则使用者可以通过访问http://<ESP32的IP地址>:81/stream来查看视频流。

3.视频WiFi传输

循环不断地从 ESP32-CAM 相机读取一帧图像，并将其编码为 JPEG 格式。编码完成后，图像被写入响应主体中，并被发送回浏览器。该循环一直执行，直到浏览器关闭连接。

  while(true){

​    fb = esp_camera_fb_get();//获取视频图片

​    if (!fb) {//未获取到图片

​      Serial.println("Camera capture failed");//串口显示失败

​      res = ESP_FAIL;

​    } else {

​      if(fb->width > 400){ //检测视频格式

​        if(fb->format != PIXFORMAT_JPEG){

​          bool jpeg_converted = frame2jpg(fb, 80, &_jpg_buf, &_jpg_buf_len);//视频格式转换

​          esp_camera_fb_return(fb);//返回图片

### 3.2.3云台舵机控制

控制舵机主要通过调用外置库<ESP32Servo>中的函数控制舵机。

通过下列代码，使用者可以通过网页向单片机发送控制信息并控制电机。

if(!strcmp(variable, "up")) {//如果收到向上的指令

​    if(servo1Pos <= 170) {//若未达到角度上线

​      servo1Pos += 10; //角度+10

​      servo1.write(servo1Pos)；//更改角度

​    }                       

## 3.3红外检测与邮件发送警报

为了进一步提升智能巡逻机器人在安全监控领域的实用性，本研究增加了红外检测人体入侵邮件警报功能。”该功能通过机器人上搭载的红外传感器，能够快速准确地检测到周围环境中是否存在未经授权的人员进入”[7]，并及时发送邮件或其他形式的警报信息给相关人员，从而避免潜在的安全隐患。本章将详细介绍该功能的具体实现原理和设计方案，具体流程如图3.5所示。

  

|      |                                                              |
| ---- | ------------------------------------------------------------ |
|      | ![wps](file:///C:/Users/15201/AppData/Local/Temp/msohtmlclip1/01/clip_image013.gif) |

 

图3.5 esp8266 设计流程图

### 3.3.1人体红外检测

红外传感器输出的信号通常为电压或数字信号。对于模拟输出的红外传感器，输出信号的大小与目标物体的温度和位置有关，需要通过模数转换器将其转换为数字信号；对于数字输出的红外传感器，输出信号的值表示目标物体的状态或距离等信息。在编程中使用红外传感器时，通常需要先初始化传感器，并设置相应的参数，如采样率、输出模式等。然后，读取传感器的输出信号，并根据具体的应用场景进行处理和判断，如判断目标物体是否存在、计算其距离或温度等。

进行接口定义，定义到gpio12（D6引脚) int PIR_sensor = 12;  

配置D6引脚为输入模式          pinMode(PIR_sensor, INPUT); 

通过数字输入读取值              val = digitalRead(PIR_sensor); 

### 3.3.2邮件发送

.邮件发送功能是通过smtp实现，esp8266连接网络，通过预设端口和信息登录邮箱，在指定情境下向使用者指定邮箱发送预定好的邮箱内容。

1.连接WiFi

//通过修改以下定义来输入WiFi名称与密码

\#define WiFi_SSID "HONOR Play4T Pro" //WiFi名称

\#define WiFi_PASSWORD "00000000"     //WiFi密码

//通过以下函数接入WiFi

\#if defined(Arduino_RASPBERRY_PI_PICO_W)

  multi.addAP(WiFi_SSID, WiFi_PASSWORD); //WiFi接入点

  multi.run();

  #else

  WiFi.begin(WiFi_SSID, WiFi_PASSWORD); //连接WiFi

  #endif

//通过while循环不断尝试连接，直到连接成功

 while (WiFi.status() != WL_CONNECTED)

  {

​    Serial.print(".");

​    delay(300);//延迟300毫秒

  #if defined(Arduino_RASPBERRY_PI_PICO_W)

​    if (millis() - ms > 10000)/超时连接失败

​      break;

  #endif

  

2.配置邮箱

本设计通过SMTP来向使用者发送邮件，所以确定要使用的SMTP服务器的地址和端口号，并获得SMTP服务器的认证信息，如使用者名和密码。具体代码如下：

 

这部分代码是定义qq邮箱的接入点以及端口号以连接smtp服务器

\#define SMTP_HOST "smtp.qq.com"//qq邮箱接入点

\#define SMTP_PORT esp_mail_smtp_port_465//端口号

 

此部分为登录qq邮箱所需账户和密码，此密码并非使用者常规登录所用密码，是smtp专用密码，具体获取途径如代码图

\#define AUTHOR_EMAIL "1609633893@qq.com"//登入邮箱

\#define AUTHOR_PASSWORD "nqnkwdywhhfmhiab"//密码

 

获取password方法如图3.6所示

 

![img](file:///C:/Users/15201/AppData/Local/Temp/msohtmlclip1/01/clip_image015.jpg)

图3.6

3.邮件发送

发送功能集成在此函数总void sending_email(){

下面代码定义了一个叫session的SMTP会话对象，它将SMTP服务器的主机名和端口分别设置为SMTP_HOST和SMTP_PORT变量的值。然后，它设置用于登录的电子邮件地址和密码，分别为AUTHOR_EMAIL和AUTHOR_PASSWORD变量的值。

session是一个SMTP会话对象，

ESP_Mail_Session session; //定义会话对向

//设置SMTP服务器的主机名

session.server.host_name = SMTP_HOST;

//设置SMTP服务器的端口号

session.server.port = SMTP_PORT;

//设置发件人的邮箱地址

session.login.email = AUTHOR_EMAIL;

//设置发件人的邮箱密码

session.login.password = AUTHOR_PASSWORD;

下面代码生成一个消息，用于发送。

  SMTP_Message message;

定义邮件名称，发送者，标题以及接收者

  message.sender.name = F("ESP Mail");//名称

  message.sender.email = AUTHOR_EMAIL;// 发件人

  message.subject = F("WARNING11");//标题

  message.addRecipient(F("Admin"), [F("1609633893@qq.com"));](mailto:F(%221609633893@qq.com%22));)

String htmlMsg 为发送的具体内容，本设备为陌生人闯入警告设备，故发送SOMEON IN YOU ROOMT 同时注明发送设备

String htmlMsg = "<p>SOMEONE IN YOUR ROOM.</p><p>The message    was sent via ESP device.</p>";

将htmlMsg变量中的HTML内容设置为邮件消息的正文，然后将字符集设置为"us-ascii"，将传输编码设置为7位（7bit），将邮件的优先级设置为低（low），最后设置邮件头部的一个附加标识"Message-ID"。

  //设置邮件正文内容为htmlMsg

message.html.content = htmlMsg;

//设置邮件正文编码格式为us-ascii

message.html.charSet = F("us-ascii");

//设置邮件正文传输编码为7位编码

message.html.transfer_encoding = Content_Transfer_Encoding::enc_7bit;

//设置邮件优先级为低

message.priority = esp_mail_smtp_priority::esp_mail_smtp_priority_low;

//添加Message-ID头部信息，用于标识邮件的唯一性

message.addHeader(F("Message-ID: abcde.fghij@gmail.com"));

4.最后一步，发送邮件 

  if (!smtp.connect(&session ))//连接检查

​    return;

  

  if (!MailClient.sendMail(&smtp, &message))//发送邮箱

​    Serial.println("Error sending Email, " + smtp.errorReason());

## 3.4温湿度和一氧化碳浓度监控

温湿度传感器和”一氧化碳（CO）浓度传感器主要是依靠esp8266的模拟输入获得数值，再经过数学处理获得具体浓度和温度”，再通过网络上传，方便使用者查看，下面会介绍所设计的网页和代码方法。

### 3.4.1 环境检测网页设计

“HTML 页面主要用于显示一些基于 WiFi 的 CO 检测的相关信息，包括 CO 报警值、温度、湿度、CO 浓度等等”[10]。环境检测网页基本示意图如下本如图3.7所示。

网页设计具体代码如下：

在head标签里面再追加了一个title标签，用于设置页面的标题为ESP8266 Butoon State。htmlCode +="<title>ESP8266 Butoon State</title>\n";

body标签里面添加了一个h1标签，用于显示页面的主标题为基于WiFi的CO检测。

  htmlCode +="</style>\n";

  htmlCode +="</head>\n";

  htmlCode +="<body>\n";

  htmlCode +="<h1>基于WiFi的CO检测</h1>\n";

  sprintf(mystr,"CO报警值:%.2f ",ad_co_bj);

  htmlCode += mystr;

  htmlCode +=" </p>\n"; 

用于增加 CO 报警值。该表单会向服务器发送一个名为 /ADD 的 POST 请求。

  htmlCode +="<form action=\"/ADD\" method=\"POST\"><input type=\"submit\" value=\"报警值增加\"></form>";

 

  htmlCode +="<p>";  

  sprintf(mystr," ");

  htmlCode += mystr;

  htmlCode +=" </p>\n";  

添加一个表单 form，用于减少 CO 报警值。该表单会向服务器发送一个名为 /DEC 的 POST 请求。

  htmlCode +="<form action=\"/DEC\" method=\"POST\"><input type=\"submit\" value=\"报警值减少\"></form>";

  htmlCode +="<p>";  

  sprintf(mystr," ");

  htmlCode += mystr;

  htmlCode +=" </p>\n";  

用于关闭 CO 报警。该表单会向服务器发送一个名为 /BEEP_OFF 的 POST 请求。

  htmlCode +="<form action=\"/BEEP_OFF\" method=\"POST\"><input type=\"submit\" value=\"取 消 报 警\"></form>";

用于显示当前温度值。其中使用 sprintf 函数将一个浮点数 t 格式化成字符串并添加到页面中。

  htmlCode +="<p>";  

  sprintf(mystr,"温度:%.2f ",t);

  htmlCode += mystr;

  htmlCode +=" </p>\n"; 

用于显示当前湿度值。其中使用 sprintf 函数将一个浮点数 h 格式化成字符串并添加到页面中。

  htmlCode +="<p>";  

  sprintf(mystr,"湿度:%.2f ",h);

  htmlCode += mystr;

  htmlCode +=" </p>\n"; 

用于显示当前 CO 浓度值。其中使用 sprintf 函数将一个浮点数 ad_co_f 格式化成字符串并添加到页面中。

  htmlCode +="<p>";  

  sprintf(mystr,"CO浓度:%.2f ",ad_co_f);

  htmlCode += mystr;

  htmlCode +=" </p>\n";   

### 3.4.2 一氧化碳以及温湿度获取

用模拟输入得到引脚的输入的输入电压得到co的浓度

ad_co = analogRead(A0);            // 获取模拟值

​    ad_co_f = ad_co * (3.3/1024);//模拟值转化为实际浓度

 

//调用DHT库，温度检测将温度读取为华氏 ，如果温度读取失败，则不要更改 T 值

float newT = dht.readTemperature();//转化为华氏摄氏度

### 3.4.3数据展示

本设计网页服务由eps8266提供，”程序搭载在esp8266的Arduino程序中，其与温湿度获取程序公用变量”[11]。

展示一氧化碳浓度的代码为：

sprintf(mystr,"CO浓度:%.2f ",ad_co_f);//展示co浓度

展示湿度代码：

sprintf(mystr,"湿度:%.2f ",h);//显示湿度

展示温度代码：

   sprintf(mystr,"温度:%.2f ",t);//显示温度