(() => {
  const SECTIONS = ['tong-quan', 'dieu-khien', 'bieu-do', 'canh-bao', 'raspberry', 'cai-dat'];
  const THRESH_KEYS = ['tempHigh', 'tempLow', 'soilDry', 'soilWet', 'airHumidityLow', 'airHumidityHigh'];

  let currentRange = 'live';
  let currentAlertCat = 'ALL';
  let latestSnapshot = null;
  let pendingConfirm = null; // { system, on, expiresAt }
  let isEditingThreshold = false;
  let isEditingPiConfig = false;
  let activePiStreamUrl = '';

  const $ = (id) => document.getElementById(id);

  function showToast(msg) {
    const t = $('toast');
    t.textContent = msg;
    t.classList.add('show');
    clearTimeout(t._timer);
    t._timer = setTimeout(() => t.classList.remove('show'), 2600);
  }

  function formatVi(num, digits = 1) {
    return Number(num).toFixed(digits).replace('.', ',');
  }

  function formatUptime(sec) {
    const d = Math.floor(sec / 86400);
    const h = Math.floor((sec % 86400) / 3600);
    return `${d} ngày ${h} giờ`;
  }

  function formatRelTime(iso) {
    if (!iso) return 'vừa xong';
    const diff = Math.max(0, Math.floor((Date.now() - new Date(iso).getTime()) / 1000));
    if (diff < 5) return 'vừa xong';
    if (diff < 60) return `${diff} giây trước`;
    if (diff < 3600) return `${Math.floor(diff / 60)} phút trước`;
    return `${Math.floor(diff / 3600)} giờ trước`;
  }

  function formatStamp(iso) {
    if (!iso) return '';
    const d = new Date(iso);
    const pad = (n) => String(n).padStart(2, '0');
    return `${pad(d.getHours())}:${pad(d.getMinutes())} ${pad(d.getDate())}-${pad(d.getMonth() + 1)}`;
  }

  // Hash & Path Routing (#cai-dat, #tong-quan, /cai-dat, etc.)
  function activateSection(id) {
    const target = SECTIONS.includes(id) ? id : 'tong-quan';
    SECTIONS.forEach((s) => {
      const el = $(s);
      if (el) el.classList.toggle('active', s === target);
    });
    document.querySelectorAll('.nav a').forEach((a) => {
      a.classList.toggle('active', a.dataset.section === target);
    });
    if (target === 'bieu-do') {
      loadCharts(currentRange);
    }
    if (target === 'raspberry' && latestSnapshot && latestSnapshot.raspberryPi) {
      syncPiStream(latestSnapshot.raspberryPi.streamUrl, latestSnapshot.raspberryPiConnected, false);
    }
  }

  function resolveInitialSection() {
    const hash = window.location.hash.replace('#', '');
    if (SECTIONS.includes(hash)) return hash;
    const path = window.location.pathname.replace(/^\//, '');
    if (SECTIONS.includes(path)) return path;
    return 'tong-quan';
  }

  window.addEventListener('hashchange', () => {
    activateSection(window.location.hash.replace('#', ''));
  });

  // Render Dashboard Snapshot
  function renderSnapshot(data) {
    latestSnapshot = data;
    const { device, thresholds, actuators, latestReading, latestLeafDiagnosis, unreadAlerts, alerts } = data;

    // Header & status
    $('onlineDot').classList.toggle('offline', !device.online);
    $('onlineText').textContent = device.online
      ? `Trực tuyến, cập nhật ${formatRelTime(device.lastSeenAt)}`
      : 'Mất kết nối ESP32';

    const isAuto = device.controlMode === 'AUTO';
    $('btnModeAuto').classList.toggle('active', isAuto);
    $('btnModeManual').classList.toggle('active', !isAuto);
    $('ghModeLabel').textContent = isAuto ? 'Đang tự điều khiển' : 'Đang điều khiển thủ công';

    // Nav unread badge
    const badge = $('navAlertBadge');
    badge.textContent = unreadAlerts;
    badge.classList.toggle('hidden', unreadAlerts <= 0);

    // Greenhouse SVG & hardware chips
    const svg = $('ghSvg');
    svg.classList.toggle('lamp-on', actuators.lampOn);
    svg.classList.toggle('fan-on', actuators.fanOn);
    svg.classList.toggle('mist-on', actuators.mistOn);
    svg.classList.toggle('pump-on', actuators.pumpOn);

    setChip('chipLamp', 'Đèn sưởi', actuators.lampOn);
    setChip('chipFan', 'Quạt', actuators.fanOn);
    setChip('chipPump', 'Bơm', actuators.pumpOn);
    setChip('chipMist', 'Phun sương', actuators.mistOn);
    setWindowChip('chipWindow', actuators.windowOpen);

    setChip('ctlLamp', 'Đèn sưởi', actuators.lampOn);
    setChip('ctlFan', 'Quạt', actuators.fanOn);
    setChip('ctlPump', 'Bơm', actuators.pumpOn);
    setChip('ctlMist', 'Phun sương', actuators.mistOn);
    setWindowChip('ctlWindow', actuators.windowOpen);

    // Sensor Gauges
    renderGauge('temp', latestReading.temperature, 10, 40, thresholds.tempLow, thresholds.tempHigh, '°C', 1, 'Lạnh', 'Nóng');
    renderGauge('hum', latestReading.airHumidity, 0, 100, thresholds.airHumidityLow, thresholds.airHumidityHigh, '%', 0, 'Khô', 'Ẩm cao');
    renderGauge('soil', latestReading.soilMoisture, 10, 100, thresholds.soilDry, thresholds.soilWet, '%', 0, 'Đất khô', 'Đất ướt');

    // AI Leaf & Latest Message
    if (latestLeafDiagnosis) {
      const leafMetaText = `${latestLeafDiagnosis.bedLocation} · ${formatRelTime(latestLeafDiagnosis.capturedAt)}`;
      const leafBadgeText = `${latestLeafDiagnosis.diseaseName} · ${latestLeafDiagnosis.confidence}%`;
      $('leafMeta').textContent = leafMetaText;
      const lb = $('leafBadge');
      lb.textContent = leafBadgeText;
      lb.classList.toggle('healthy', latestLeafDiagnosis.healthy);
      $('leafRec').textContent = latestLeafDiagnosis.recommendation;

      if ($('piLeafMeta')) $('piLeafMeta').textContent = leafMetaText;
      if ($('piLeafBadge')) {
        $('piLeafBadge').textContent = leafBadgeText;
        $('piLeafBadge').classList.toggle('healthy', latestLeafDiagnosis.healthy);
      }
      if ($('piLeafRec')) $('piLeafRec').textContent = latestLeafDiagnosis.recommendation;
    }
    $('latestMsgText').textContent = device.latestMessage || '';
    $('latestMsgTime').textContent = formatRelTime(device.latestMessageAt);

    // Raspberry Pi Panel
    renderRaspberryPi(data.raspberryPi, data.raspberryPiConnected);

    // Controls section
    $('autoInfoBanner').classList.toggle('hidden', !isAuto);
    const sysMap = {
      heating: actuators.heatingOn,
      cooling: actuators.coolingOn,
      watering: actuators.wateringOn,
      soilDrying: actuators.soilDryingOn,
      humidifying: actuators.humidifyingOn,
      ventilating: actuators.ventilatingOn
    };
    Object.entries(sysMap).forEach(([key, val]) => {
      const sw = $(`sw-${key}`);
      const card = $(`card-${key}`);
      if (sw) {
        sw.checked = val;
        sw.disabled = isAuto;
      }
      if (card) card.classList.toggle('disabled', isAuto);
    });

    // ESP32 metadata
    const espSource = $('espSource');
    if (espSource) {
      espSource.textContent = data.esp32HardwareConnected
        ? 'ESP32 thật (đang kết nối)'
        : (data.simulatorEnabled ? 'Đang chạy giả lập' : 'Chờ ESP32 thật...');
      espSource.style.color = data.esp32HardwareConnected ? 'var(--leaf)' : '';
    }
    const swSim = $('swSimulator');
    if (swSim) swSim.checked = !!data.simulatorEnabled;
    $('espHost').textContent = device.hostname;
    $('espIp').textContent = device.ipAddress;
    $('espWifi').textContent = `${device.wifiRssi} dBm (${device.wifiRssi > -67 ? 'tốt' : 'trung bình'})`;
    $('espUptime').textContent = formatUptime(device.uptimeSeconds);
    $('espFw').textContent = device.firmwareVersion;
    $('btnToggleConn').textContent = device.online ? 'Ngắt' : 'Kết nối lại';

    // Threshold inputs (only sync when user isn't dragging)
    if (!isEditingThreshold) {
      THRESH_KEYS.forEach((k) => {
        const num = $(`num-${k}`);
        const rng = $(`rng-${k}`);
        if (num && rng && thresholds[k] !== undefined) {
          num.value = thresholds[k];
          rng.value = thresholds[k];
        }
      });
    }

    // Alerts
    renderAlerts(alerts);
  }

  function setChip(id, label, on) {
    const el = $(id);
    if (!el) return;
    el.classList.toggle('on', on);
    el.textContent = `${label}: ${on ? 'chạy' : 'tắt'}`;
  }

  function setWindowChip(id, open) {
    const el = $(id);
    if (!el) return;
    el.classList.toggle('on', !!open);
    el.textContent = `Cửa sổ: ${open ? 'mở' : 'đóng'}`;
  }

  function renderRaspberryPi(pi, connected) {
    if (!pi) return;
    const isOnline = !!(connected || pi.online);
    const liveBadge = $('piLiveBadge');
    if (liveBadge) {
      liveBadge.textContent = isOnline ? 'TRỰC TUYẾN' : 'NGOẠI TUYẾN';
      liveBadge.classList.toggle('online', isOnline);
    }
    if ($('piStatusText')) {
      $('piStatusText').textContent = isOnline
        ? `Cập nhật ${formatRelTime(pi.lastSeenAt)}`
        : 'Chờ kết nối';
    }
    if ($('piCpuTemp')) $('piCpuTemp').textContent = `${formatVi(pi.cpuTemp || 0, 1)} °C`;
    if ($('piCpuUsage')) $('piCpuUsage').textContent = `${formatVi(pi.cpuUsage || 0, 0)} %`;
    if ($('piMemUsage')) $('piMemUsage').textContent = `${formatVi(pi.memoryUsage || 0, 0)} %`;
    if ($('piDeviceName')) $('piDeviceName').textContent = pi.deviceName || 'Raspberry Pi';
    if ($('piHostname')) $('piHostname').textContent = pi.hostname || 'raspberrypi.local';
    if ($('piIp')) $('piIp').textContent = pi.ipAddress || '-';
    if ($('piCameraReady')) {
      $('piCameraReady').textContent = pi.cameraReady ? 'Sẵn sàng' : 'Chưa kích hoạt';
      $('piCameraReady').style.color = pi.cameraReady ? 'var(--leaf)' : '';
    }
    if ($('piAiModel')) $('piAiModel').textContent = pi.aiModel || '-';
    if ($('piUptime')) $('piUptime').textContent = formatUptime(pi.uptimeSeconds || 0);
    if ($('piLatestNote')) $('piLatestNote').textContent = pi.latestNote || '';

    if (!isEditingPiConfig) {
      if ($('inpPiName')) $('inpPiName').value = pi.deviceName || '';
      if ($('inpPiIp')) $('inpPiIp').value = pi.ipAddress || '';
      if ($('inpPiStreamUrl')) $('inpPiStreamUrl').value = pi.streamUrl || '';
    }

    if ($('raspberry') && $('raspberry').classList.contains('active')) {
      syncPiStream(pi.streamUrl, isOnline, false);
    }
  }

  function syncPiStream(streamUrl, isOnline, forceReload) {
    const img = $('piStreamImg');
    const ph = $('piCamPlaceholder');
    if (!img || !ph) return;

    if (!streamUrl || !isOnline) {
      if (!forceReload) {
        img.classList.add('hidden');
        ph.classList.remove('hidden');
        activePiStreamUrl = '';
        return;
      }
    }

    const isSnapshotImage = /\.(jpe?g|png)(\?.*)?$/i.test(streamUrl);
    if (forceReload || isSnapshotImage || activePiStreamUrl !== streamUrl) {
      activePiStreamUrl = streamUrl;
      const sep = streamUrl.includes('?') ? '&' : '?';
      img.onload = () => {
        img.classList.remove('hidden');
        ph.classList.add('hidden');
      };
      img.onerror = () => {
        img.classList.add('hidden');
        ph.classList.remove('hidden');
      };
      img.src = `${streamUrl}${sep}_t=${Date.now()}`;
    }
  }

  function renderGauge(prefix, val, min, max, low, high, unit, digits, lowLabel, highLabel) {
    const pct = (v) => Math.max(0, Math.min(100, ((v - min) / (max - min)) * 100));
    if (val === null || val === undefined || val < 0) {
      // -1 = cảm biến mất tín hiệu (ESP32 báo không xác định)
      $(`${prefix}Val`).textContent = 'Không xác định';
      $(`${prefix}Pin`).style.left = '0%';
      $(`${prefix}LowTick`).style.left = `${pct(low)}%`;
      $(`${prefix}HighTick`).style.left = `${pct(high)}%`;
      $(`${prefix}ThreshText`).textContent = `Ngưỡng: ${formatVi(low, digits)} – ${formatVi(high, digits)}${unit}`;
      const st0 = $(`${prefix}Status`);
      st0.className = 'status-chip hot';
      st0.textContent = 'Mất cảm biến';
      return;
    }
    $(`${prefix}Val`).textContent = `${formatVi(val, digits)} ${unit}`;
    $(`${prefix}Pin`).style.left = `${pct(val)}%`;
    $(`${prefix}LowTick`).style.left = `${pct(low)}%`;
    $(`${prefix}HighTick`).style.left = `${pct(high)}%`;
    $(`${prefix}ThreshText`).textContent = `Ngưỡng: ${formatVi(low, digits)} – ${formatVi(high, digits)}${unit}`;

    const st = $(`${prefix}Status`);
    st.className = 'status-chip';
    if (val > high) {
      st.textContent = highLabel;
      st.classList.add(prefix === 'temp' ? 'hot' : 'wet');
    } else if (val < low) {
      st.textContent = lowLabel;
      st.classList.add(prefix === 'temp' ? 'cold' : 'dry');
    } else {
      st.textContent = 'Bình thường';
    }
  }

  function renderAlerts(allAlerts) {
    const list = $('alertList');
    const filtered = currentAlertCat === 'ALL'
      ? allAlerts
      : allAlerts.filter((a) => a.category === currentAlertCat);

    if (!filtered.length) {
      list.innerHTML = `<li class="card muted-text" style="text-align:center;">Không có cảnh báo nào trong mục này.</li>`;
      return;
    }

    list.innerHTML = filtered.map((a) => {
      const ico = a.category === 'THRESHOLD' ? '!' : (a.category === 'WRONG_ACTION' ? '⚠' : '🍃');
      return `
        <li class="alert-item ${a.read ? '' : 'new'}">
          <div class="alert-ico ${a.category}">${ico}</div>
          <div class="alert-body">
            <div class="alert-top">
              <span class="alert-title">${escapeHtml(a.title)}</span>
              <span class="alert-time">${formatStamp(a.createdAt)}</span>
            </div>
            <div class="alert-desc">${escapeHtml(a.description)}</div>
          </div>
        </li>
      `;
    }).join('');
  }

  function escapeHtml(str) {
    return String(str || '').replace(/[&<>"']/g, (m) => ({ '&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;' }[m]));
  }

  // SVG Area/Line Chart Renderer with Threshold Lines
  async function loadCharts(range) {
    try {
      const res = await fetch(`/api/v1/charts?range=${encodeURIComponent(range)}`);
      const points = await res.json();
      if (!latestSnapshot) return;
      const cfg = latestSnapshot.thresholds;
      drawChart('svgTempChart', 'metaTempChart', points.map((p) => p.temperature), 10, 40, cfg.tempLow, cfg.tempHigh, '°C', '#d33a23');
      drawChart('svgHumChart', 'metaHumChart', points.map((p) => p.airHumidity), 0, 100, cfg.airHumidityLow, cfg.airHumidityHigh, '%', '#0284c7');
      drawChart('svgSoilChart', 'metaSoilChart', points.map((p) => p.soilMoisture).filter((v) => v >= 0), 10, 100, cfg.soilDry, cfg.soilWet, '%', '#1d6a33');
    } catch (e) {
      console.error(e);
    }
  }

  function drawChart(svgId, metaId, values, minY, maxY, lowT, highT, unit, color) {
    const svg = $(svgId);
    const meta = $(metaId);
    if (!values.length) {
      meta.textContent = 'Chưa có dữ liệu';
      svg.innerHTML = '';
      return;
    }

    const vMin = Math.min(...values);
    const vMax = Math.max(...values);
    meta.textContent = `Ngưỡng: ${highT} / ${lowT} ${unit} · Thấp nhất ${formatVi(vMin)} · Cao nhất ${formatVi(vMax)}`;

    const W = 500, H = 190, padL = 36, padR = 12, padT = 14, padB = 24;
    const plotW = W - padL - padR;
    const plotH = H - padT - padB;
    const toY = (v) => padT + plotH - ((v - minY) / (maxY - minY)) * plotH;
    const toX = (i) => padL + (values.length === 1 ? plotW / 2 : (i / (values.length - 1)) * plotW);

    const pts = values.map((v, i) => `${toX(i).toFixed(1)},${toY(v).toFixed(1)}`).join(' ');
    const areaPts = `${padL},${padT + plotH} ${pts} ${toX(values.length - 1).toFixed(1)},${padT + plotH}`;
    const yHigh = toY(highT).toFixed(1);
    const yLow = toY(lowT).toFixed(1);

    svg.innerHTML = `
      <line x1="${padL}" y1="${yHigh}" x2="${W - padR}" y2="${yHigh}" stroke="#d33a23" stroke-dasharray="5 4" stroke-width="1.5" opacity="0.8"/>
      <text x="4" y="${Number(yHigh) + 4}" font-size="11" fill="#d33a23">${highT}</text>
      <line x1="${padL}" y1="${yLow}" x2="${W - padR}" y2="${yLow}" stroke="#d33a23" stroke-dasharray="5 4" stroke-width="1.5" opacity="0.65"/>
      <text x="4" y="${Number(yLow) + 4}" font-size="11" fill="#d33a23">${lowT}</text>
      <polygon points="${areaPts}" fill="${color}" opacity="0.14"/>
      <polyline points="${pts}" fill="none" stroke="${color}" stroke-width="2.6" stroke-linejoin="round" stroke-linecap="round"/>
    `;
  }

  // API Helpers
  async function fetchSnapshot() {
    try {
      const res = await fetch('/api/v1/dashboard');
      const data = await res.json();
      renderSnapshot(data);
      if ($('bieu-do').classList.contains('active')) {
        loadCharts(currentRange);
      }
    } catch (e) {
      console.error(e);
    }
  }

  // Event Bindings
  $('btnModeAuto').addEventListener('click', async () => {
    await fetch('/api/v1/mode', {
      method: 'POST', headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ mode: 'AUTO' })
    });
    clearWrongAction();
    showToast('Đã chuyển sang chế độ Tự động');
    fetchSnapshot();
  });

  $('btnModeManual').addEventListener('click', async () => {
    await fetch('/api/v1/mode', {
      method: 'POST', headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ mode: 'MANUAL' })
    });
    showToast('Đã chuyển sang chế độ Thủ công');
    fetchSnapshot();
  });

  function clearWrongAction() {
    pendingConfirm = null;
    $('wrongActionBanner').classList.add('hidden');
    document.querySelectorAll('.ctl-card').forEach((c) => c.classList.remove('warning-highlight'));
  }

  document.querySelectorAll('[data-system]').forEach((input) => {
    input.addEventListener('change', async (e) => {
      const system = e.target.dataset.system;
      const on = e.target.checked;
      const now = Date.now();
      const confirmed = !!(pendingConfirm && pendingConfirm.system === system && pendingConfirm.on === on && pendingConfirm.expiresAt > now);

      const res = await fetch('/api/v1/control', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ system, on, confirmed })
      });
      const result = await res.json();

      if (result.requiresConfirmation) {
        e.target.checked = !on; // revert until 2nd tap
        pendingConfirm = { system, on, expiresAt: now + 10000 };
        const banner = $('wrongActionBanner');
        banner.textContent = `⚠️ ${result.warningMessage}`;
        banner.classList.remove('hidden');
        document.querySelectorAll('.ctl-card').forEach((c) => c.classList.remove('warning-highlight'));
        $(`card-${system}`).classList.add('warning-highlight');
        clearTimeout(banner._timer);
        banner._timer = setTimeout(clearWrongAction, 10000);
        return;
      }

      clearWrongAction();
      if (!result.applied && result.warningMessage) {
        showToast(result.warningMessage);
      } else {
        showToast(confirmed ? 'Đã xác nhận thao tác thủ công' : 'Đã cập nhật thiết bị');
      }
      fetchSnapshot();
    });
  });

  // Emergency Stop Modal
  $('btnStopAll').addEventListener('click', () => $('stopModal').classList.add('open'));
  $('btnCancelStop').addEventListener('click', () => $('stopModal').classList.remove('open'));
  $('btnConfirmStop').addEventListener('click', async () => {
    $('stopModal').classList.remove('open');
    await fetch('/api/v1/control/stop-all', { method: 'POST' });
    clearWrongAction();
    showToast('Đã tắt tất cả hệ thống');
    fetchSnapshot();
  });

  // Charts Range Pills
  $('chartRangePills').addEventListener('click', (e) => {
    const btn = e.target.closest('.pill');
    if (!btn) return;
    currentRange = btn.dataset.range;
    $('chartRangePills').querySelectorAll('.pill').forEach((p) => p.classList.toggle('active', p === btn));
    loadCharts(currentRange);
  });

  // Alerts Filter & Mark Read
  $('alertFilterPills').addEventListener('click', (e) => {
    const btn = e.target.closest('.pill');
    if (!btn) return;
    currentAlertCat = btn.dataset.cat;
    $('alertFilterPills').querySelectorAll('.pill').forEach((p) => p.classList.toggle('active', p === btn));
    if (latestSnapshot) renderAlerts(latestSnapshot.alerts);
  });

  $('btnMarkAllRead').addEventListener('click', async () => {
    await fetch('/api/v1/alerts/read-all', { method: 'POST' });
    showToast('Đã đánh dấu tất cả cảnh báo là đã đọc');
    fetchSnapshot();
  });

  // Sync Paired Number & Range Inputs in Settings (#cai-dat)
  THRESH_KEYS.forEach((k) => {
    const num = $(`num-${k}`);
    const rng = $(`rng-${k}`);
    if (!num || !rng) return;
    num.addEventListener('input', () => { isEditingThreshold = true; rng.value = num.value; });
    rng.addEventListener('input', () => { isEditingThreshold = true; num.value = rng.value; });
  });

  $('thresholdForm').addEventListener('submit', async (e) => {
    e.preventDefault();
    const payload = {};
    THRESH_KEYS.forEach((k) => { payload[k] = Number($(`num-${k}`).value); });
    await fetch('/api/v1/thresholds', {
      method: 'PUT',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify(payload)
    });
    isEditingThreshold = false;
    showToast('Đã lưu ngưỡng điều khiển vào PostgreSQL');
    fetchSnapshot();
  });

  $('btnResetThresholds').addEventListener('click', async () => {
    await fetch('/api/v1/thresholds/reset', { method: 'POST' });
    isEditingThreshold = false;
    showToast('Đã khôi phục ngưỡng mặc định');
    fetchSnapshot();
  });

  // Demo Actions
  const swSimulatorEl = $('swSimulator');
  if (swSimulatorEl) {
    swSimulatorEl.addEventListener('change', async (e) => {
      const enabled = e.target.checked;
      await fetch('/api/v1/settings/simulator', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ enabled })
      });
      showToast(enabled ? 'Đã bật chế độ giả lập ESP32' : 'Đã tắt giả lập — đang chờ ESP32 thật');
      fetchSnapshot();
    });
  }

  $('btnToggleConn').addEventListener('click', async () => {
    const res = await fetch('/api/v1/demo/toggle-connection', { method: 'POST' });
    const dev = await res.json();
    showToast(dev.online ? 'ESP32 đã kết nối lại' : 'Đã giả lập mất kết nối ESP32');
    fetchSnapshot();
  });

  const btnCaptureLeaf = $('btnCaptureLeaf');
  if (btnCaptureLeaf) {
    btnCaptureLeaf.addEventListener('click', async () => {
      const res = await fetch('/api/v1/demo/capture-leaf', { method: 'POST' });
      const diag = await res.json();
      showToast(`AI lá (${diag.bedLocation}): ${diag.diseaseName} · ${diag.confidence}%`);
      fetchSnapshot();
    });
  }

  // Raspberry Pi Controls
  ['inpPiName', 'inpPiIp', 'inpPiStreamUrl'].forEach((id) => {
    const el = $(id);
    if (el) el.addEventListener('input', () => { isEditingPiConfig = true; });
  });

  const piConfigForm = $('piConfigForm');
  if (piConfigForm) {
    piConfigForm.addEventListener('submit', async (e) => {
      e.preventDefault();
      const payload = {
        deviceName: $('inpPiName').value.trim(),
        ipAddress: $('inpPiIp').value.trim(),
        streamUrl: $('inpPiStreamUrl').value.trim()
      };
      await fetch('/api/v1/raspberry/config', {
        method: 'PUT',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify(payload)
      });
      isEditingPiConfig = false;
      showToast('Đã lưu cấu hình Raspberry Pi');
      syncPiStream(payload.streamUrl, true, true);
      fetchSnapshot();
    });
  }

  const btnPiCapture = $('btnPiCapture');
  if (btnPiCapture) {
    btnPiCapture.addEventListener('click', async () => {
      const res = await fetch('/api/v1/raspberry/capture', { method: 'POST' });
      const data = await res.json();
      showToast(data.message || 'Đã gửi lệnh chụp xuống Raspberry Pi');
      fetchSnapshot();
    });
  }

  const btnPiReloadStream = $('btnPiReloadStream');
  if (btnPiReloadStream) {
    btnPiReloadStream.addEventListener('click', () => {
      const url = ($('inpPiStreamUrl') && $('inpPiStreamUrl').value.trim())
        || (latestSnapshot && latestSnapshot.raspberryPi && latestSnapshot.raspberryPi.streamUrl);
      if (!url) {
        showToast('Chưa có đường dẫn Camera Stream');
        return;
      }
      showToast('Đang tải lại luồng Camera Raspberry Pi...');
      syncPiStream(url, true, true);
    });
  }

  const btnPiDemoCapture = $('btnPiDemoCapture');
  if (btnPiDemoCapture) {
    btnPiDemoCapture.addEventListener('click', async () => {
      const res = await fetch('/api/v1/demo/capture-leaf', { method: 'POST' });
      const diag = await res.json();
      showToast(`Mẫu thử AI lá (${diag.bedLocation}): ${diag.diseaseName} · ${diag.confidence}%`);
      fetchSnapshot();
    });
  }

  // Init
  activateSection(resolveInitialSection());
  fetchSnapshot();
  // 2 giây: đổi chế độ bằng nút trên tủ ESP32 hiển thị lên Web gần như ngay lập tức
  setInterval(fetchSnapshot, 2000);
})();
