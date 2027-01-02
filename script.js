const video = document.getElementById('cameraFeed');
const aiStatus = document.getElementById('aiStatus');
const liveAimDist = document.getElementById('liveAimDist');
const scannerScreen = document.getElementById('scannerScreen');
const resultsScreen = document.getElementById('resultsScreen');
const snapshotCanvas = document.getElementById('snapshotCanvas');
const distCMDisplay = document.getElementById('distCM');
const distMMDisplay = document.getElementById('distMM');
const aiObjectDisplay = document.getElementById('aiObject');
const aiConfidenceDisplay = document.getElementById('aiConfidence');

const diagSuspected = document.getElementById('diagSuspected');
const diagUnverified = document.getElementById('diagUnverified');
const diagAction = document.getElementById('diagAction');

let latestDistanceMM = null;
let mobileNetModel = null;

// 1. Load MobileNetV2
async function loadAIModel() {
  try {
    aiStatus.textContent = 'Loading AI...';
    mobileNetModel = await mobilenet.load({ version: 2, alpha: 1.0 });
    aiStatus.textContent = 'AI Ready';
  } catch (err) {
    aiStatus.textContent = 'AI Offline';
    console.error('AI load error:', err);
  }
}

// 2. Start live camera
async function startCamera() {
  try {
    const stream = await navigator.mediaDevices.getUserMedia({
      video: { facingMode: { ideal: 'environment' } },
      audio: false
    });
    video.srcObject = stream;
  } catch (err) {
    aiStatus.textContent = 'Camera Error';
    console.error(err);
  }
}

// 3. Poll ESP32 distance over DiaScan-Network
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

// 4. Smart Domain Category Mapper (Combines Top-3 AI predictions into real-world groups)
function classifyDomainCategory(predictions) {
  const combinedText = predictions.map(p => p.className.toLowerCase()).join(' ');
  const totalTopScore = predictions.reduce((sum, p) => sum + p.probability, 0);

  if (/(laptop|computer|monitor|screen|keyboard|mouse|modem|router|adapter|plug|switch|cellular|phone|ipod|hard disc|printer|speaker|television|remote)/.test(combinedText)) {
    return { category: 'Electronics / Electrical Device', domain: 'electronics', combinedConf: totalTopScore };
  }
  if (/(bottle|cup|mug|pitcher|can|jar|thermos|goblet|beaker|jug)/.test(combinedText)) {
    return { category: 'Liquid Container / Vessel', domain: 'container', combinedConf: totalTopScore };
  }
  if (/(fan|heater|oven|microwave|refrigerator|washer|toaster|iron|stove|radiator)/.test(combinedText)) {
    return { category: 'Household Appliance / Thermal Unit', domain: 'appliance', combinedConf: totalTopScore };
  }
  if (/(book|notebook|binder|envelope|packet|carton|box|wallet)/.test(combinedText)) {
    return { category: 'Document / Packaging / Case', domain: 'general', combinedConf: totalTopScore };
  }
  return { category: predictions[0].className.split(',')[0].toUpperCase(), domain: 'general', combinedConf: predictions[0].probability };
}

// 5. Deterministic Diagnostic Rules Engine (Fuses Visual AI + VL53L1X Distance)
function generateDiagnosticReport(predictions, domainInfo, distanceMM) {
  const topLabel = predictions[0].className.split(',')[0].toUpperCase();
  const topConf = Math.round(predictions[0].probability * 100);
  const distCM = distanceMM !== null ? (distanceMM / 10.0) : null;

  let suspected = '';
  let unverified = 'Surface temperature is unverified (AMG8833 thermal module not yet attached). Internal component condition cannot be seen visually.';
  let action = '';

  // Rule A: Distance & Alignment Check (VL53L1X Sensor Fusion)
  let rangeNote = '';
  if (distCM === null) {
    rangeNote = 'ESP32 distance sensor is offline, so target depth is unverified.';
  } else if (distanceMM === 0) {
    rangeNote = 'VL53L1X reported 0 mm (check sensor pin contact or aim within 15–100 cm).';
  } else if (distCM < 12) {
    rangeNote = `Target is very close (${distCM.toFixed(1)} cm) — camera field of view may be partially cropped.`;
  } else if (distCM > 60) {
    rangeNote = `Target is far (${distCM.toFixed(1)} cm) — narrow laser beam may drift off small objects.`;
  } else {
    rangeNote = `Target is within optimal diagnostic range (${distCM.toFixed(1)} cm).`;
  }

  // Rule B: Confidence & Domain Interpretation
  if (topConf < 30 && domainInfo.combinedConf < 0.45) {
    suspected = `Visual match is low confidence (${topConf}%). The object may be partially outside the frame, angled, or in low light. ${rangeNote}`;
    action = 'Center the full object inside the blue crosshair box at 20–40 cm distance under brighter lighting and scan again.';
  } else if (domainInfo.domain === 'electronics') {
    suspected = `Target appears to be an ${domainInfo.category} (closest match: ${topLabel}). ${rangeNote}`;
    action = 'Inspect power cords, vents, and connectors for visible wear. Once the AMG8833 thermal sensor is connected, scan for localized hotspots (>55°C).';
  } else if (domainInfo.domain === 'appliance') {
    suspected = `Target appears to be a ${domainInfo.category} (${topLabel}). ${rangeNote}`;
    action = 'Check airflow vents for dust blockage. Future thermal scan will verify normal operating vs. overheating zones.';
  } else if (domainInfo.domain === 'container') {
    suspected = `Target appears to be a ${domainInfo.category} (${topLabel}). ${rangeNote}`;
    action = 'Note: Shiny metal or transparent plastic surfaces can reflect infrared readings when thermal sensing is added.';
  } else {
    suspected = `Target identified as ${domainInfo.category} (primary match: ${topLabel}, ${topConf}%). ${rangeNote}`;
    action = 'Verify physical alignment with the center crosshair. If scanning a technical component, move closer (15–35 cm) for clearer detail.';
  }

  diagSuspected.textContent = suspected;
  diagUnverified.textContent = unverified;
  diagAction.textContent = action;
}

// 6. Capture frame, run wider-crop MobileNetV2, and generate diagnostic report
async function takeScan() {
  const ctx = snapshotCanvas.getContext('2d');

  if (video.videoWidth > 0 && video.videoHeight > 0) {
    snapshotCanvas.width = video.videoWidth;
    snapshotCanvas.height = video.videoHeight;
    ctx.drawImage(video, 0, 0, snapshotCanvas.width, snapshotCanvas.height);
  }

  // Lock in distance reading
  if (latestDistanceMM !== null) {
    distCMDisplay.textContent = (latestDistanceMM / 10.0).toFixed(1) + ' cm';
    distMMDisplay.textContent = `(${latestDistanceMM} mm)`;
  } else {
    distCMDisplay.textContent = 'Offline';
    distMMDisplay.textContent = '(Connect to DiaScan-Network)';
  }

  aiObjectDisplay.textContent = 'Analyzing...';
  aiConfidenceDisplay.textContent = 'Running sensor fusion & visual AI...';
  scannerScreen.classList.remove('active');
  resultsScreen.classList.add('active');

  if (!mobileNetModel) {
    aiObjectDisplay.textContent = 'AI Not Loaded';
    aiConfidenceDisplay.textContent = 'Wait for AI Ready badge before scanning.';
    return;
  }

  // Wider 78% crop around the center crosshair so full objects stay inside the frame
  const cropSize = Math.min(snapshotCanvas.width, snapshotCanvas.height) * 0.78;
  const cropX = (snapshotCanvas.width - cropSize) / 2;
  const cropY = (snapshotCanvas.height - cropSize) / 2;

  const cropCanvas = document.createElement('canvas');
  cropCanvas.width = 224;
  cropCanvas.height = 224;
  cropCanvas.getContext('2d').drawImage(
    snapshotCanvas,
    cropX, cropY, cropSize, cropSize,
    0, 0, 224, 224
  );

  // Draw active scan zone rectangle on snapshot
  ctx.strokeStyle = '#38bdf8';
  ctx.lineWidth = 4;
  ctx.strokeRect(cropX, cropY, cropSize, cropSize);

  const predictions = await mobileNetModel.classify(cropCanvas);
  const domainInfo = classifyDomainCategory(predictions);

  const primaryLabel = predictions[0].className.split(',')[0].toUpperCase();
  const confPercent = Math.round(predictions[0].probability * 100);

    if (confPercent < 40 && domainInfo.combinedConf < 0.45) {
    aiObjectDisplay.textContent = 'UNVERIFIED TARGET';
    aiConfidenceDisplay.textContent = `Low visual confidence (${confPercent}% — closest: ${primaryLabel}). Hold closer & center target.`;
  } else {
    aiObjectDisplay.textContent = `${domainInfo.category}`;
    aiConfidenceDisplay.textContent = `Top match: ${primaryLabel} (${confPercent}%) • Group confidence: ${Math.round(domainInfo.combinedConf * 100)}%`;
  }

  // Run deterministic diagnostic rules
  generateDiagnosticReport(predictions, domainInfo, latestDistanceMM);
}

// 7. Return to live camera screen
function resetToCamera() {
  resultsScreen.classList.remove('active');
  scannerScreen.classList.add('active');
}

// 8. Maximize toggle on the Diagnosis output box
function toggleMaximize() {
  const box = document.getElementById('outputBox');
  box.classList.toggle('maximized');
}

startCamera();
loadAIModel();
setInterval(pollESP32Distance, 250);
