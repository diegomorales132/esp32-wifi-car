// Needs ONE library: "WebSockets" by Markus Sattler (Arduino IDE > Library Manager)
#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>

const char* ssid = "YOUR_WIFI_NAME";
const char* pass = "YOUR_WIFI_PASSWORD";

const int IN1 = 19, IN2 = 18, IN3 = 17, IN4 = 16;
const int ENA = 21, ENB = 4;

WebServer server(80);
WebSocketsServer ws(81);
unsigned long lastCmd = 0;

// a = channel A (OUT1/OUT2), b = channel B (OUT3/OUT4); -1 back, 0 stop, 1 forward
const bool INVERT_A = false;
const bool INVERT_B = true;

void drive(int a, int b) {
  if (INVERT_A) a = -a;
  if (INVERT_B) b = -b;
  digitalWrite(IN1, a > 0); digitalWrite(IN2, a < 0);
  digitalWrite(IN3, b > 0); digitalWrite(IN4, b < 0);
}

const char PAGE[] PROGMEM = R"(
<!DOCTYPE html><html><head>
<meta name='viewport' content='width=device-width,initial-scale=1,user-scalable=no'>
<style>
html,body{margin:0;height:100%;overflow:hidden}
body{font-family:sans-serif;text-align:center;user-select:none;touch-action:none;display:flex;flex-direction:column;justify-content:center;align-items:center}
.row{display:flex;justify-content:center}
button{width:28vmin;height:20vmin;font-size:8vmin;margin:1.5vmin;border-radius:4vmin}
.gap{width:28vmin;margin:1.5vmin}
</style></head><body>
<div class='row'><button id='f'>&#9650;</button></div>
<div class='row'><button id='l'>&#9664;</button><div class='gap'></div><button id='r'>&#9654;</button></div>
<div class='row'><button id='b'>&#9660;</button></div>
<script>
let sock=null,timer=null,cur='s';
function connect(){
  sock=new WebSocket('ws://'+location.hostname+':81/');
  sock.onclose=()=>setTimeout(connect,500);
}
function send(c){if(sock&&sock.readyState===1)sock.send(c);}
function start(c){cur=c;send(c);clearInterval(timer);timer=setInterval(()=>send(cur),200);}
function stop(){clearInterval(timer);cur='s';send('s');}
for(const id of ['f','b','l','r']){
  const e=document.getElementById(id);
  e.addEventListener('touchstart',ev=>{ev.preventDefault();start(id);});
  e.addEventListener('touchend',ev=>{ev.preventDefault();stop();});
  e.addEventListener('touchcancel',ev=>{ev.preventDefault();stop();});
  e.addEventListener('mousedown',()=>start(id));
  e.addEventListener('mouseup',stop);
}
connect();
</script></body></html>
)";

void onWs(uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
  if (type == WStype_DISCONNECTED) { drive(0, 0); return; }
  if (type != WStype_TEXT || length < 1) return;
  switch (payload[0]) {
    case 'f': drive(1, 1); break;
    case 'b': drive(-1, -1); break;
    case 'l': drive(-1, 1); break;
    case 'r': drive(1, -1); break;
    default:  drive(0, 0); break;
  }
  lastCmd = millis();
}

void setup() {
  Serial.begin(115200);
  int pins[] = {IN1, IN2, IN3, IN4, ENA, ENB};
  for (int p : pins) pinMode(p, OUTPUT);
  digitalWrite(ENA, HIGH);
  digitalWrite(ENB, HIGH);
  drive(0, 0);

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(ssid, pass);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println();
  Serial.println(WiFi.localIP());

  server.on("/", []() { server.sendHeader("Connection", "close"); server.send_P(200, "text/html", PAGE); });
  server.begin();
  ws.begin();
  ws.onEvent(onWs);
}

void loop() {
  ws.loop();
  server.handleClient();
  if (millis() - lastCmd > 600) drive(0, 0);   // failsafe: stop if the phone goes quiet
}
