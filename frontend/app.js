// ----------------- 注册 -----------------
async function register() {
  const username = document.getElementById('username').value;
  const password = document.getElementById('password').value;

  const res = await fetch('http://localhost:5000/register', {
    method: 'POST',
    headers: {'Content-Type':'application/json'},
    body: JSON.stringify({ username, password })
  });

  alert(await res.text());
}

// ----------------- 登录 -----------------
async function login() {
  const username = document.getElementById('username').value;
  const password = document.getElementById('password').value;

  const res = await fetch('http://localhost:5000/login', {
    method: 'POST',
    headers: {'Content-Type':'application/json'},
    body: JSON.stringify({ username, password })
  });

  const data = await res.json();
  if (data.status === 'ok') {
    // 保存 token 和 username
    localStorage.setItem('token', data.token);
    localStorage.setItem('username', username);

    // 跳转到 dashboard 页面
    window.location.href = 'dashboard.html';
  } else {
    alert('Login failed');
  }
}
// ----------------- 文件管理 -----------------
async function listFiles() {
  const username = localStorage.getItem('username');
  const res = await fetch(`http://localhost:5000/files?username=${username}`);
  const files = await res.json();

  const ul = document.getElementById('fileList');
  ul.innerHTML = '';
  files.forEach(f => {
    const li = document.createElement('li');
    li.textContent = f;
    ul.appendChild(li);
  });
}

async function uploadFile() {
  const username = localStorage.getItem('username');
  const file = document.getElementById('fileInput').files[0];
  if (!file) return alert('Choose a file');

  const reader = new FileReader();
  reader.onload = async () => {
    const res = await fetch(`http://localhost:5000/upload?username=${username}&filename=${file.name}`, {
      method: 'POST',
      body: reader.result
    });
    alert(await res.text());
    listFiles();
  };
  reader.readAsArrayBuffer(file);
}

// 页面加载时列出文件
document.addEventListener('DOMContentLoaded', () => {
  document.getElementById('user').textContent = localStorage.getItem('username');
  listFiles();
});
// ----------------- WebSocket -----------------
let ws;
function connectWS() {
  ws = new WebSocket('ws://localhost:5002/ws');

  ws.onopen = () => console.log('WS connected');
  ws.onmessage = msg => {
    const li = document.createElement('li');
    li.textContent = msg.data;
    document.getElementById('chatList').appendChild(li);
  };
}

function sendMsg() {
  const text = document.getElementById('msg').value;
  if (ws && ws.readyState === WebSocket.OPEN) {
    ws.send(text);
    document.getElementById('msg').value = '';
  }
}

document.addEventListener('DOMContentLoaded', connectWS);
