const express = require('express');
const bodyParser = require('body-parser');
const { spawn } = require('child_process');
const path = require('path');

const app = express();
const PORT = process.env.PORT || 1004;

app.use(bodyParser.json());

// Serve static files from ../public (server.js inside backend/)
app.use(express.static(path.join(__dirname, '../public')));

// Route for password check
app.post('/check', (req, res) => {
  const { password } = req.body;
  if (typeof password !== 'string') {
    return res.status(400).json({ error: 'No password provided' });
  }

  const binPath = path.join(__dirname, process.platform === 'win32' ? 'analyzer.exe' : 'analyzer');

  // Safer: send password via stdin
  const proc = spawn(binPath);

  let output = '';
  let errorOut = '';

  proc.stdout.on('data', (data) => { output += data.toString(); });
  proc.stderr.on('data', (data) => { errorOut += data.toString(); });

  proc.on('close', () => {
    if (errorOut) console.error('Analyzer stderr:', errorOut);
    try {
      const json = JSON.parse(output.trim());
      if (!json.strength && json.category) json.strength = json.category;
      res.json(json);
    } catch (e) {
      res.status(500).json({ error: 'Invalid analyzer output', raw: output });
    }
  });

  // Write password to analyzer stdin
  proc.stdin.write(password);
  proc.stdin.end();
});

app.listen(PORT, () => {
  console.log(`Server running on http://localhost:${PORT}`);
});