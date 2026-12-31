function toggleMaximize() {
  const box = document.getElementById('outputBox');
  box.classList.toggle('maximized');
}

async function startCamera() {
  const video = document.getElementById('cameraFeed');
  const camStatus = document.getElementById('camStatus');

  try {
    const stream = await navigator.mediaDevices.getUserMedia({
      video: { facingMode: { ideal: 'environment' } },
      audio: false
    });
    video.srcObject = stream;
    camStatus.textContent = 'Camera Active';
  } catch (err) {
    camStatus.textContent = 'Camera Error: ' + err.name;
    console.error(err);
  }
}

startCamera();
