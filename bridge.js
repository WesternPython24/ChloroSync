require('dotenv').config();
const PORT = process.env.PORT || 3000;
const express = require('express');
const http = require('http');
const WebSocket = require('ws');
const path = require('path');

const app = express();
const server = http.createServer(app);
app.use(express.static(path.join(__dirname, 'public/HTML')));
app.use(express.static(path.join(__dirname, 'public')));
const wsFrontend = new WebSocket.Server({ server });
connectToBackend();
wsFrontend.on('connection', (ws, req) => {
  console.log('\nRequest URL:', req.url);
  heartbeat(ws);

  if(req.url.includes('browser')) { 
    ws.type = 'browser';
    console.log(new Date().toLocaleString() + ` Browser client connected \n` );
  }

  ws.on('close', () => {
  console.log('Client disconnected');
  });
  ws.on('error', (error) => {
    console.error('WebSocket error:', error);
  });

});

server.listen(PORT, '0.0.0.0', () => {
  console.log(`Server and WebSockets are running on port ${PORT}`);
});

function heartbeat(ws) {
  ws.isAlive = true;
  ws.on('pong', () => {
    ws.isAlive = true;
  });
  const interval = setInterval(() => {
    if (ws.readyState !== WebSocket.OPEN) return;
    if (!ws.isAlive) {
      ws.terminate();
      return;
    }
    ws.isAlive = false;
    ws.ping();
  }, 30000);
  ws.on('close', () => clearInterval(interval));
}


function connectToBackend() {
  const backendUrl = process.env.BACKEND_URL;
  const wsBackend = new WebSocket(backendUrl);
  wsBackend.on('open', () => {
    console.log('Connected to backend WebSocket server at ' + backendUrl);
    heartbeat(wsBackend);
  });
  wsBackend.on('message', (message) => {
    console.log( new Date().toLocaleString() + `  Received: ${message}` );
    wsFrontend.clients.forEach((client) => {
      if (client.readyState === WebSocket.OPEN && client.type === 'browser') {
        message = message.toString();
        console.log( `Sending: ${message} to frontend clients \n`);
        client.send(message);
      }
    });
  });
  wsBackend.on('close', () => {
    console.log('Connection to backend WebSocket server closed, attempting to reconnect...');
    setTimeout(connectToBackend, 5000);
  });
  wsBackend.on('error', (error) => {
    console.error('WebSocket error:', error);
  });
}