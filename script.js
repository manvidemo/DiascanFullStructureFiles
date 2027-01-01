const video = document.getElementById('cameraFeed');
const camStatus = document.getElementById('camStatus');
const liveAimDist = document.getElementById('liveAimDist');
const scannerScreen = document.getElementById('scannerScreen');
const resultsScreen = document.getElementById('resultsScreen');
const snapshotCanvas = document.getElementById('snapshotCanvas');
const distCMDisplay = document.getElementById('distCM');
const distMMDisplay = document.getElementById('distMM');

let latestDistanceMM = null;

// 1. Start live camera immediately when page opens
async function startCamera() {
  try {
    const stream = await navigator.mediaDevices.getUserMedia({
      video: { facingMode: { ideal: 'environment' } },
      audio: false
    });
    video.srcObject = stream;
    camStatus.textContent = 'Camera Ready';
  } catch (err) {
    camStatus.textContent = 'Camera Error: ' + err.name;
    console.error(err);
  }
}

// 2. Continuously poll live distance from ESP32 over DiaScan-Network
async function pollESP32Distance() {
  if (!scannerScreen.classList.contains('active')) return;

  try {
    const response = await fetch('http://192.168.4.1/distance');

    const data = await response.json();
    latestDistanceMM = data.mm;

    const cm = (latestDistanceMM / 10.0).toFixed(1);
    liveAimDist.textContent = `Dist: ${cm} cm`;
  } catch (err) {
    latestDistanceMM = null;
    liveAimDist.textContent = 'ESP32: Offline';
  }
}

// 3. Capture frame + lock in distance reading & switch to DIASCAN output
function takeScan() {
  if (video.videoWidth > 0 && video.videoHeight > 0) {
    snapshotCanvas.width = video.videoWidth;
    snapshotCanvas.height = video.videoHeight;
    const ctx = snapshotCanvas.getContext('2d');
    ctx.drawImage(video, 0, 0, snapshotCanvas.width, snapshotCanvas.height);
  }

  if (latestDistanceMM !== null) {
    distCMDisplay.textContent = (latestDistanceMM / 10.0).toFixed(1) + ' cm';
    distMMDisplay.textContent = `(${latestDistanceMM} mm)`;
  } else {
    distCMDisplay.textContent = 'Offline';
    distMMDisplay.textContent = '(Connect to DiaScan-Network)';
  }

  scannerScreen.classList.remove('active');
  resultsScreen.classList.add('active');
}

// 4. Return to live camera screen
function resetToCamera() {
  resultsScreen.classList.remove('active');
  scannerScreen.classList.add('active');
}

// 5. Maximize toggle on the Diagnosis output box
function toggleMaximize() {
  const box = document.getElementById('outputBox');
  box.classList.toggle('maximized');
}

startCamera();
setInterval(pollESP32Distance, 250);
