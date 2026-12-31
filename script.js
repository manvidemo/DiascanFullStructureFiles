const video = document.getElementById('cameraFeed');
const camStatus = document.getElementById('camStatus');
const scannerScreen = document.getElementById('scannerScreen');
const resultsScreen = document.getElementById('resultsScreen');
const snapshotCanvas = document.getElementById('snapshotCanvas');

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

// 2. Capture frame & switch to DIASCAN diagnosis screen
function takeScan() {
  // Capture current video frame onto the canvas (ready for TensorFlow.js AI later!)
  if (video.videoWidth > 0 && video.videoHeight > 0) {
    snapshotCanvas.width = video.videoWidth;
    snapshotCanvas.height = video.videoHeight;
    const ctx = snapshotCanvas.getContext('2d');
    ctx.drawImage(video, 0, 0, snapshotCanvas.width, snapshotCanvas.height);
  }

  // Switch from Camera Screen to Results Screen
  scannerScreen.classList.remove('active');
  resultsScreen.classList.add('active');
}

// 3. Return to live camera screen to scan another object
function resetToCamera() {
  resultsScreen.classList.remove('active');
  scannerScreen.classList.add('active');
}

// 4. Maximize toggle on the Diagnosis output box
function toggleMaximize() {
  const box = document.getElementById('outputBox');
  box.classList.toggle('maximized');
}

startCamera();
