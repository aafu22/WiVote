#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266HTTPClient.h>

// ------------------ Wi-Fi Settings ------------------
const char* ssid = "Aafu";
const char* password = "aafu2210";

// ------------------ ThingSpeak Settings ------------------
String apiKey = "WYDXUWK30JCUDIS6";
const char* serverTS = "api.thingspeak.com";

// ------------------ ESP Server ------------------
ESP8266WebServer serverWeb(80);
WiFiClient client;

// ------------------ Vote Counts ------------------
int votesA = 0, votesB = 0, votesC = 0, votesD = 0;

// ------------------ Send Data to ThingSpeak ------------------
void sendToThingSpeak() {
  if (client.connect(serverTS, 80)) {
    String postStr = apiKey;
    postStr += "&field1=" + String(votesA);
    postStr += "&field2=" + String(votesB);
    postStr += "&field3=" + String(votesC);
    postStr += "&field4=" + String(votesD);
    postStr += "\r\n\r\n";
    client.print("POST /update HTTP/1.1\n");
    client.print("Host: api.thingspeak.com\n");
    client.print("Connection: close\n");
    client.print("X-THINGSPEAKAPIKEY: " + apiKey + "\n");
    client.print("Content-Type: application/x-www-form-urlencoded\n");
    client.print("Content-Length: ");
    client.print(postStr.length());
    client.print("\n\n");
    client.print(postStr);
    Serial.println("✅ Data sent to ThingSpeak");
  }
}

// ------------------ Web Page ------------------
String getHTML() {
  String html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name='viewport' content='width=device-width, initial-scale=1'>
<style>
  body{font-family:Arial;text-align:center;background:#f7f7f7;}
  button{width:120px;height:50px;margin:10px;font-size:18px;border:none;border-radius:10px;cursor:pointer;}
  .a{background:#3498db;color:white;} .b{background:#2ecc71;color:white;}
  .c{background:#e67e22;color:white;} .d{background:#9b59b6;color:white;}
  .winner{font-size:24px;color:red;margin:20px;}
  .chart{display:flex;justify-content:center;align-items:flex-end;height:300px;margin:20px;}
  .bar{width:50px;margin:0 15px;border-radius:10px;display:flex;align-items:flex-end;justify-content:center;color:white;font-weight:bold;transition: height 0.5s, background 0.5s;}
</style>
</head>
<body>
<h2>Wi-Fi Voting System</h2>
<p>Click a button to cast your vote</p>
<button class='a' onclick="location.href='/voteA'">Vote A</button>
<button class='b' onclick="location.href='/voteB'">Vote B</button>
<button class='c' onclick="location.href='/voteC'">Vote C</button>
<button class='d' onclick="location.href='/voteD'">Vote D</button>
<div class='winner' id='winner'>Winner: -</div>
<div class='chart'>
  <div id='barA' class='bar'>0</div>
  <div id='barB' class='bar'>0</div>
  <div id='barC' class='bar'>0</div>
  <div id='barD' class='bar'>0</div>
</div>
<script>
async function updateBars(){
  const response = await fetch('/votes');
  const data = await response.json();
  const maxVotes = Math.max(data.votesA, data.votesB, data.votesC, data.votesD, 1);

  // Update bar heights
  document.getElementById('barA').style.height = (data.votesA / maxVotes * 100) + '%';
  document.getElementById('barB').style.height = (data.votesB / maxVotes * 100) + '%';
  document.getElementById('barC').style.height = (data.votesC / maxVotes * 100) + '%';
  document.getElementById('barD').style.height = (data.votesD / maxVotes * 100) + '%';

  // Update vote numbers
  document.getElementById('barA').innerText = data.votesA;
  document.getElementById('barB').innerText = data.votesB;
  document.getElementById('barC').innerText = data.votesC;
  document.getElementById('barD').innerText = data.votesD;

  // Update bar colors
  document.getElementById('barA').style.background = '#3498db';
  document.getElementById('barB').style.background = '#2ecc71';
  document.getElementById('barC').style.background = '#e67e22';
  document.getElementById('barD').style.background = '#9b59b6';

  // Determine winner
  let maxVote = Math.max(data.votesA, data.votesB, data.votesC, data.votesD);
  let winner = '-';
  if(maxVote > 0){ // Only show winner if at least one vote
    let winners = [];
    if(data.votesA === maxVote) winners.push('A');
    if(data.votesB === maxVote) winners.push('B');
    if(data.votesC === maxVote) winners.push('C');
    if(data.votesD === maxVote) winners.push('D');
    winner = winners.length === 1 ? winners[0] : winners.join(', ');
  }
  document.getElementById('winner').innerText = 'Winner: ' + winner;
}

setInterval(updateBars, 1000);
updateBars();
</script>
</body>
</html>
)rawliteral";
  return html;
}

// ------------------ Handlers ------------------
void handleRoot() { serverWeb.send(200, "text/html", getHTML()); }
void handleVoteA() { votesA++; sendToThingSpeak(); serverWeb.send(200, "text/html", getHTML()); }
void handleVoteB() { votesB++; sendToThingSpeak(); serverWeb.send(200, "text/html", getHTML()); }
void handleVoteC() { votesC++; sendToThingSpeak(); serverWeb.send(200, "text/html", getHTML()); }
void handleVoteD() { votesD++; sendToThingSpeak(); serverWeb.send(200, "text/html", getHTML()); }

// Return votes as JSON
void handleVotes() {
  String json = "{";
  json += "\"votesA\":" + String(votesA) + ",";
  json += "\"votesB\":" + String(votesB) + ",";
  json += "\"votesC\":" + String(votesC) + ",";
  json += "\"votesD\":" + String(votesD);
  json += "}";
  serverWeb.send(200, "application/json", json);
}

// ------------------ Setup ------------------
void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  unsigned long startTime = millis();
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    if (millis() - startTime > 20000) {
      Serial.println("\n❌ Failed to connect WiFi");
      break;
    }
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✅ Connected to WiFi!");
    Serial.println("ESP8266 IP Address: " + WiFi.localIP().toString());
  }

  serverWeb.on("/", handleRoot);
  serverWeb.on("/voteA", handleVoteA);
  serverWeb.on("/voteB", handleVoteB);
  serverWeb.on("/voteC", handleVoteC);
  serverWeb.on("/voteD", handleVoteD);
  serverWeb.on("/votes", handleVotes);
  serverWeb.begin();
  Serial.println("✅ Web server started");
}

// ------------------ Loop ------------------
void loop() {
  serverWeb.handleClient();
}
