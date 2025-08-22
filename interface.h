#ifndef INTERFACE_H
#define INTERFACE_H

const char webpage[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <title>ESP32 Control Panel</title>
  <style>
    body {
      font-family: Arial, sans-serif;
      margin: 0;
      padding: 0;
      background-color: #f4f4f9;
      display: flex;
      justify-content: center;
      align-items: center;
      height: 100vh;
      color: #333;
    }
    .container {
      background-color: #fff;
      border-radius: 8px;
      box-shadow: 0 4px 8px rgba(0, 0, 0, 0.1);
      padding: 30px;
      width: 100%;
      max-width: 500px;
      text-align: center;
    }
    h1 {
      color: #D65B4A; /* Red brick color */
      margin-bottom: 20px;
    }
    h3 {
      color: #4CAF50;
      margin-bottom: 10px;
    }
    .form-group {
      margin-bottom: 20px;
      text-align: left;
    }
    .form-group label {
      font-weight: bold;
      color: #555;
      display: block;
      margin-bottom: 5px;
    }
    .form-group input {
      width: 100%;
      padding: 10px;
      font-size: 16px;
      border: 1px solid #ddd;
      border-radius: 4px;
      box-sizing: border-box;
      margin-bottom: 10px;
      transition: border 0.3s ease;
    }
    .form-group input:focus {
      border-color: #D65B4A; /* Red brick color */
    }
    button {
      padding: 10px 20px;
      font-size: 16px;
      background-color: #D65B4A; /* Red brick color */
      color: white;
      border: none;
      border-radius: 4px;
      cursor: pointer;
      width: 100%;
      transition: background-color 0.3s;
    }
    button:hover {
      background-color: #c84a3b; /* Darker red brick */
    }
    #status {
      margin-top: 20px;
      color: #f44336;
      font-size: 14px;
      text-align: left;
    }
  </style>
</head>
<body>

<div class="container">
  <h1>ESP32 Control Panel</h1>

  <form id="wifiForm">
    <h3>Update Wi-Fi Credentials</h3>
    <div class="form-group">
      <label for="ssid">WiFi SSID:</label>
      <input type="text" id="ssid" name="ssid" placeholder="Enter WiFi SSID">
    </div>

    <div class="form-group">
      <label for="password">WiFi Password:</label>
      <input type="password" id="password" name="password" placeholder="Enter WiFi Password">
    </div>

    <button type="button" onclick="updateWiFi()">Update Wi-Fi</button>
  </form>

  <form id="messageForm">
    <h3>Send MQTT Message</h3>
    <div class="form-group">
      <label for="message">Message:</label>
      <input type="text" id="message" name="message" placeholder="Enter your message here">
    </div>

    <button type="button" onclick="sendMessage()">Send Message</button>
  </form>

  <p id="status"></p>
</div>

<script>
  function updateWiFi() {
    const ssid = document.getElementById('ssid').value;
    const password = document.getElementById('password').value;

    if (!ssid || !password) {
      document.getElementById('status').innerText = 'WiFi SSID and Password are required.';
      return;
    }

    document.getElementById('status').innerText = 'Updating Wi-Fi...';

    fetch('/updateWiFi', {
      method: 'POST',
      headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
      body: 'ssid=' + encodeURIComponent(ssid) + '&password=' + encodeURIComponent(password),
    })
    .then(response => response.text())
    .then(data => {
      document.getElementById('status').innerText = data;
    })
    .catch(error => {
      console.error('Error:', error);
      document.getElementById('status').innerText = 'Failed to update Wi-Fi credentials.';
    });
  }

  function sendMessage() {
    const message = document.getElementById('message').value;

    if (!message) {
      document.getElementById('status').innerText = 'Message is required.';
      return;
    }

    document.getElementById('status').innerText = 'Sending message...';

    fetch('/send', {
      method: 'POST',
      headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
      body: 'message=' + encodeURIComponent(message),
    })
    .then(response => response.text())
    .then(data => {
      document.getElementById('status').innerText = data;
    })
    .catch(error => {
      console.error('Error:', error);
      document.getElementById('status').innerText = 'Failed to send the message.';
    });
  }
</script>

</body>
</html>
)rawliteral";

#endif
