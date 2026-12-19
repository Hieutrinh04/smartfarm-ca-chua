package com.smartfarm.cachua.service;

import com.smartfarm.cachua.dto.*;
import com.smartfarm.cachua.model.*;
import com.smartfarm.cachua.repository.*;
import org.springframework.beans.factory.annotation.Value;
import org.springframework.scheduling.annotation.Scheduled;
import org.springframework.stereotype.Service;
import org.springframework.transaction.annotation.Transactional;

import java.time.LocalDateTime;
import java.util.Collections;
import java.util.List;
import java.util.Map;
import java.util.Random;

@Service
public class SmartFarmService {

    private final DeviceStatusRepository deviceRepo;
    private final ThresholdConfigRepository thresholdRepo;
    private final ActuatorStateRepository actuatorRepo;
    private final SensorReadingRepository sensorRepo;
    private final AlertEventRepository alertRepo;
    private final LeafDiagnosisRepository leafRepo;
    private final RaspberryPiStatusRepository raspberryRepo;
    private final Esp32BridgeClient esp32Bridge;

    @Value("${smartfarm.simulator.enabled:true}")
    private boolean simulatorEnabled;

    private volatile LocalDateTime lastHardwareTelemetryAt;
    private volatile LocalDateTime lastRaspberryHeartbeatAt;
    private final Random random = new Random();
    private int leafSampleIndex = 0;

    // Đồng bộ 2 chiều với ESP32 (ESP32 là nơi chạy chế độ Tự động & giữ ngưỡng thật)
    private volatile String pendingMode;              // chế độ Web/Mobile vừa chọn, chờ ESP32 xác nhận
    private volatile LocalDateTime pendingModeAt;
    private volatile LocalDateTime thresholdsPushedAt; // ngưỡng Web/Mobile vừa đổi, chờ ESP32 xác nhận

    private static final String[] SYSTEMS = {"heating", "cooling", "watering", "soilDrying", "humidifying", "ventilating"};

    public SmartFarmService(
            DeviceStatusRepository deviceRepo,
            ThresholdConfigRepository thresholdRepo,
            ActuatorStateRepository actuatorRepo,
            SensorReadingRepository sensorRepo,
            AlertEventRepository alertRepo,
            LeafDiagnosisRepository leafRepo,
            RaspberryPiStatusRepository raspberryRepo,
            Esp32BridgeClient esp32Bridge
    ) {
        this.deviceRepo = deviceRepo;
        this.thresholdRepo = thresholdRepo;
        this.actuatorRepo = actuatorRepo;
        this.sensorRepo = sensorRepo;
        this.alertRepo = alertRepo;
        this.leafRepo = leafRepo;
        this.raspberryRepo = raspberryRepo;
        this.esp32Bridge = esp32Bridge;
    }

    public DeviceStatus getDeviceStatus() {
        return deviceRepo.findAll().stream().findFirst().orElseGet(() -> deviceRepo.save(new DeviceStatus()));
    }

    public ThresholdConfig getThresholds() {
        return thresholdRepo.findAll().stream().findFirst().orElseGet(() -> thresholdRepo.save(new ThresholdConfig()));
    }

    public ActuatorState getActuatorState() {
        return actuatorRepo.findAll().stream().findFirst().orElseGet(() -> actuatorRepo.save(new ActuatorState()));
    }

    public SensorReading getLatestReading() {
        return sensorRepo.findTopByOrderByRecordedAtDesc()
                .orElseGet(() -> sensorRepo.save(new SensorReading(29.8, 74.0, 66.0, LocalDateTime.now())));
    }

    public LeafDiagnosis getLatestLeafDiagnosis() {
        return leafRepo.findTopByOrderByCapturedAtDesc()
                .orElseGet(() -> leafRepo.save(new LeafDiagnosis(
                        "Lá khỏe mạnh", 96, "Luống 1",
                        "Lá cà chua phát triển tốt, tiếp tục duy trì chế độ chăm sóc hiện tại.",
                        true, LocalDateTime.now()
                )));
    }

    public boolean isSimulatorEnabled() {
        return simulatorEnabled;
    }

    public boolean isEsp32HardwareConnected() {
        return lastHardwareTelemetryAt != null
                && lastHardwareTelemetryAt.isAfter(LocalDateTime.now().minusSeconds(20));
    }

    public RaspberryPiStatus getRaspberryPiStatus() {
        RaspberryPiStatus pi = raspberryRepo.findAll().stream()
                .findFirst()
                .orElseGet(() -> raspberryRepo.save(new RaspberryPiStatus()));
        if (pi.isOnline() && !isRaspberryPiConnected()) {
            pi.setOnline(false);
            raspberryRepo.save(pi);
        }
        return pi;
    }

    public boolean isRaspberryPiConnected() {
        return lastRaspberryHeartbeatAt != null
                && lastRaspberryHeartbeatAt.isAfter(LocalDateTime.now().minusSeconds(25));
    }

    @Transactional
    public Map<String, Object> ingestRaspberryHeartbeat(RaspberryHeartbeatDto req) {
        LocalDateTime now = LocalDateTime.now();
        this.lastRaspberryHeartbeatAt = now;

        RaspberryPiStatus pi = getRaspberryPiStatus();
        boolean wasOffline = !pi.isOnline();
        pi.setOnline(true);
        pi.setLastSeenAt(now);

        if (req.deviceName() != null && !req.deviceName().isBlank()) pi.setDeviceName(req.deviceName().trim());
        if (req.hostname() != null && !req.hostname().isBlank()) pi.setHostname(req.hostname().trim());
        if (req.ipAddress() != null && !req.ipAddress().isBlank()) pi.setIpAddress(req.ipAddress().trim());
        if (req.streamUrl() != null && !req.streamUrl().isBlank()) pi.setStreamUrl(req.streamUrl().trim());
        if (req.cpuTemp() != null) pi.setCpuTemp(round1(req.cpuTemp()));
        if (req.cpuUsage() != null) pi.setCpuUsage(round1(req.cpuUsage()));
        if (req.memoryUsage() != null) pi.setMemoryUsage(round1(req.memoryUsage()));
        if (req.uptimeSeconds() != null) pi.setUptimeSeconds(req.uptimeSeconds());
        if (req.cameraReady() != null) pi.setCameraReady(req.cameraReady());
        if (req.aiModel() != null && !req.aiModel().isBlank()) pi.setAiModel(req.aiModel().trim());
        if (req.latestNote() != null && !req.latestNote().isBlank()) {
            pi.setLatestNote(req.latestNote().trim());
        } else if (wasOffline) {
            pi.setLatestNote("Raspberry Pi đã kết nối và sẵn sàng.");
        }

        boolean shouldCapture = pi.isCaptureRequested();
        if (shouldCapture) {
            pi.setCaptureRequested(false);
        }
        raspberryRepo.save(pi);

        return Map.of(
                "status", pi,
                "captureRequested", shouldCapture
        );
    }

    @Transactional
    public RaspberryPiStatus updateRaspberryConfig(RaspberryConfigDto dto) {
        RaspberryPiStatus pi = getRaspberryPiStatus();
        if (dto.deviceName() != null && !dto.deviceName().isBlank()) {
            pi.setDeviceName(dto.deviceName().trim());
        }
        if (dto.ipAddress() != null && !dto.ipAddress().isBlank()) {
            pi.setIpAddress(dto.ipAddress().trim());
        }
        if (dto.streamUrl() != null && !dto.streamUrl().isBlank()) {
            pi.setStreamUrl(dto.streamUrl().trim());
        }
        pi.setLatestNote("Đã lưu cấu hình Raspberry Pi từ Web Dashboard.");
        return raspberryRepo.save(pi);
    }

    @Transactional
    public Map<String, Object> requestRaspberryCapture() {
        RaspberryPiStatus pi = getRaspberryPiStatus();
        if (!isRaspberryPiConnected()) {
            return Map.of(
                    "queued", false,
                    "connected", false,
                    "message", "Raspberry Pi đang ngoại tuyến. Hãy chạy pi_agent.py trên Raspberry Pi hoặc dùng nút Chụp mẫu thử."
            );
        }
        pi.setCaptureRequested(true);
        pi.setLatestNote("Đang chờ Raspberry Pi chụp ảnh & phân tích bệnh lá...");
        raspberryRepo.save(pi);
        return Map.of(
                "queued", true,
                "connected", true,
                "message", "Đã gửi lệnh chụp & phân tích lá xuống Raspberry Pi."
        );
    }

    @Transactional
    public LeafDiagnosis ingestRaspberryLeafReport(LeafReportDto req) {
        RaspberryPiStatus pi = getRaspberryPiStatus();
        pi.setCaptureRequested(false);
        pi.setLastSeenAt(LocalDateTime.now());
        pi.setOnline(true);
        this.lastRaspberryHeartbeatAt = LocalDateTime.now();
        pi.setLatestNote("AI vừa phân tích lá: " + req.diseaseName() + " (" + req.confidence() + "%).");
        raspberryRepo.save(pi);
        return ingestLeafReport(req);
    }

    @Transactional
    public boolean setSimulatorEnabled(boolean enabled) {
        this.simulatorEnabled = enabled;
        DeviceStatus device = getDeviceStatus();
        if (!enabled && !isEsp32HardwareConnected()) {
            device.setOnline(false);
            device.setLatestMessage("Đã tắt giả lập — đang chờ tín hiệu từ ESP32 thật.");
            device.setLatestMessageAt(LocalDateTime.now());
            deviceRepo.save(device);
        } else if (enabled) {
            device.setOnline(true);
            device.setLastSeenAt(LocalDateTime.now());
            device.setLatestMessage("Đã bật chế độ giả lập dữ liệu ESP32.");
            device.setLatestMessageAt(LocalDateTime.now());
            deviceRepo.save(device);
        }
        return this.simulatorEnabled;
    }

    public DashboardSnapshotDto getSnapshot() {
        return new DashboardSnapshotDto(
                getDeviceStatus(),
                getThresholds(),
                getActuatorState(),
                getLatestReading(),
                getLatestLeafDiagnosis(),
                alertRepo.countByReadFalse(),
                alertRepo.findTop50ByOrderByCreatedAtDesc(),
                simulatorEnabled,
                isEsp32HardwareConnected(),
                getRaspberryPiStatus(),
                isRaspberryPiConnected()
        );
    }

    public List<SensorReading> getChartHistory(String range) {
        LocalDateTime now = LocalDateTime.now();
        if ("7d".equalsIgnoreCase(range)) {
            return sensorRepo.findByRecordedAtAfterOrderByRecordedAtAsc(now.minusDays(7));
        }
        if ("24h".equalsIgnoreCase(range)) {
            return sensorRepo.findByRecordedAtAfterOrderByRecordedAtAsc(now.minusHours(24));
        }
        if ("1h".equalsIgnoreCase(range)) {
            return sensorRepo.findByRecordedAtAfterOrderByRecordedAtAsc(now.minusHours(1));
        }
        // live (last 30 points)
        List<SensorReading> latest = sensorRepo.findTop60ByOrderByRecordedAtDesc();
        if (latest.size() > 30) {
            latest = latest.subList(0, 30);
        }
        Collections.reverse(latest);
        return latest;
    }

    public List<AlertEvent> getAlerts(String category) {
        if (category == null || category.isBlank() || "ALL".equalsIgnoreCase(category)) {
            return alertRepo.findTop50ByOrderByCreatedAtDesc();
        }
        return alertRepo.findTop50ByCategoryOrderByCreatedAtDesc(category.toUpperCase());
    }

    @Transactional
    public DeviceStatus setControlMode(String mode) {
        String normalized = "MANUAL".equalsIgnoreCase(mode) ? "MANUAL" : "AUTO";
        boolean toAuto = "AUTO".equals(normalized);

        DeviceStatus device = getDeviceStatus();
        device.setControlMode(normalized);
        device.setLatestMessage(toAuto
                ? "Đã chuyển sang chế độ Tự động điều khiển theo ngưỡng."
                : "Đã chuyển sang chế độ Thủ công.");
        device.setLatestMessageAt(LocalDateTime.now());
        deviceRepo.save(device);

        if (isEsp32HardwareConnected()) {
            // ESP32 tự chạy Tự động theo ngưỡng Bảng 2.1 -> màn hình TFT đổi chế độ ngay
            pendingMode = normalized;
            pendingModeAt = LocalDateTime.now();
            var res = esp32Bridge.sendMode(toAuto);
            if (res.isPresent()) {
                esp32Bridge.fetchStatusJson().ifPresent(json -> syncFromEsp32(json, LocalDateTime.now()));
            }
        } else if (toAuto) {
            ActuatorState act = getActuatorState();
            applyAutoControl(getLatestReading(), getThresholds(), act, device);
        }
        return getDeviceStatus();
    }

    private static int systemIndex(String system) {
        for (int i = 0; i < SYSTEMS.length; i++) if (SYSTEMS[i].equals(system)) return i;
        return -1;
    }

    /** Hệ thống đối nghịch (không chạy cùng lúc): sưởi/làm mát, tưới/làm khô, phun sương/thông gió. */
    private static int partnerIndex(int idx) {
        return switch (idx) {
            case 0 -> 1; case 1 -> 0;
            case 2 -> 3; case 3 -> 2;
            case 4 -> 5; case 5 -> 4;
            default -> -1;
        };
    }

    private static boolean getSys(ActuatorState a, int idx) {
        return switch (idx) {
            case 0 -> a.isHeatingOn();
            case 1 -> a.isCoolingOn();
            case 2 -> a.isWateringOn();
            case 3 -> a.isSoilDryingOn();
            case 4 -> a.isHumidifyingOn();
            case 5 -> a.isVentilatingOn();
            default -> false;
        };
    }

    private static void setSys(ActuatorState a, int idx, boolean on) {
        switch (idx) {
            case 0 -> a.setHeatingOn(on);
            case 1 -> a.setCoolingOn(on);
            case 2 -> a.setWateringOn(on);
            case 3 -> a.setSoilDryingOn(on);
            case 4 -> a.setHumidifyingOn(on);
            case 5 -> a.setVentilatingOn(on);
            default -> { }
        }
    }

    @Transactional
    public ControlResponseDto controlSystem(ControlCommandDto cmd) {
        DeviceStatus device = getDeviceStatus();
        ActuatorState state = getActuatorState();
        SensorReading reading = getLatestReading();
        ThresholdConfig cfg = getThresholds();

        if (!"MANUAL".equalsIgnoreCase(device.getControlMode())) {
            return new ControlResponseDto(
                    false,
                    false,
                    "Chế độ Tự động đang điều khiển theo ngưỡng. Hãy chuyển sang Thủ công để tự bật tắt.",
                    state,
                    alertRepo.countByReadFalse()
            );
        }

        int idx = systemIndex(cmd.system());
        if (idx < 0) throw new IllegalArgumentException("Hệ thống không hợp lệ: " + cmd.system());

        // Safety Guard (Bảng 2.1): cảnh báo thao tác ngược khuyến nghị
        String wrongActionWarning = checkWrongAction(cmd.system(), cmd.on(), reading, cfg);
        if (wrongActionWarning != null && !cmd.confirmed()) {
            return new ControlResponseDto(
                    false,
                    true,
                    wrongActionWarning + " Chạm lại trong 10 giây để xác nhận.",
                    state,
                    alertRepo.countByReadFalse()
            );
        }

        if (wrongActionWarning != null && cmd.confirmed()) {
            alertRepo.save(new AlertEvent(
                    "WRONG_ACTION",
                    "WARNING",
                    "Thao tác sai: " + systemLabel(cmd.system()),
                    wrongActionWarning + " (Người dùng đã xác nhận " + (cmd.on() ? "bật" : "tắt") + " thủ công).",
                    false,
                    LocalDateTime.now()
            ));
        }

        boolean esp = isEsp32HardwareConnected();
        int partner = partnerIndex(idx);
        if (esp) {
            // Tắt hệ thống đối nghịch trước rồi mới bật -> trạng thái ESP32 và Web/Mobile luôn trùng nhau
            if (cmd.on() && partner >= 0 && getSys(state, partner)) {
                esp32Bridge.sendSystemCommand(partner, false, true);
            }
            var res = esp32Bridge.sendSystemCommand(idx, cmd.on(), true);
            if (res.isPresent() && res.get().contains("\"ok\":false")) {
                String m = extractString(res.get(), "msg");
                esp32Bridge.fetchStatusJson().ifPresent(json -> syncFromEsp32(json, LocalDateTime.now()));
                return new ControlResponseDto(false, false,
                        m != null && !m.isBlank() ? m : "ESP32 từ chối lệnh.",
                        getActuatorState(), alertRepo.countByReadFalse());
            }
        }

        setSys(state, idx, cmd.on());
        if (cmd.on() && partner >= 0) setSys(state, partner, false);
        state.syncHardwareFlags();
        actuatorRepo.save(state);

        device.setLatestMessage((cmd.on() ? "Thủ công bật " : "Thủ công tắt ") + systemLabel(cmd.system()) + ".");
        device.setLatestMessageAt(LocalDateTime.now());
        deviceRepo.save(device);

        if (esp) {
            esp32Bridge.fetchStatusJson().ifPresent(json -> syncFromEsp32(json, LocalDateTime.now()));
            state = getActuatorState();
        }
        return new ControlResponseDto(true, false, null, state, alertRepo.countByReadFalse());
    }

    @Transactional
    public ActuatorState emergencyStopAll() {
        // ESP32 chỉ nhận lệnh tắt khi ở Thủ công -> chuyển Thủ công trước
        pendingMode = "MANUAL";
        pendingModeAt = LocalDateTime.now();
        esp32Bridge.sendMode(false);
        esp32Bridge.sendAllOff();
        ActuatorState state = getActuatorState();
        state.turnOffAll();
        actuatorRepo.save(state);

        DeviceStatus device = getDeviceStatus();
        device.setControlMode("MANUAL");
        device.setLatestMessage("Đã tắt khẩn cấp tất cả hệ thống.");
        device.setLatestMessageAt(LocalDateTime.now());
        deviceRepo.save(device);
        return state;
    }

    @Transactional
    public ThresholdConfig updateThresholds(ThresholdUpdateDto dto) {
        ThresholdConfig cfg = getThresholds();
        // Cùng giới hạn & khoảng cách tối thiểu như firmware ESP32 (normalizeThresholds)
        double tLow = round1(clamp(dto.tempLow(), 5.0, 25.0));
        double tHigh = round1(clamp(dto.tempHigh(), 22.0, 40.0));
        if (tHigh < tLow + 3) tHigh = tLow + 3;
        double sLow = Math.round(clamp(dto.soilDry(), 30.0, 80.0));
        double sHigh = Math.round(clamp(dto.soilWet(), 60.0, 100.0));
        if (sHigh < sLow + 10) sHigh = Math.min(100, sLow + 10);
        double hLow = Math.round(clamp(dto.airHumidityLow(), 30.0, 85.0));
        double hHigh = Math.round(clamp(dto.airHumidityHigh(), 50.0, 98.0));
        if (hHigh < hLow + 5) hHigh = Math.min(98, hLow + 5);

        cfg.setTempLow(tLow);
        cfg.setTempHigh(tHigh);
        cfg.setSoilDry(sLow);
        cfg.setSoilWet(sHigh);
        cfg.setAirHumidityLow(hLow);
        cfg.setAirHumidityHigh(hHigh);
        cfg.setUpdatedAt(LocalDateTime.now());
        thresholdRepo.save(cfg);
        afterThresholdChange(cfg);
        return cfg;
    }

    @Transactional
    public ThresholdConfig resetThresholds() {
        ThresholdConfig cfg = getThresholds();
        cfg.resetDefaults();
        thresholdRepo.save(cfg);
        afterThresholdChange(cfg);
        return cfg;
    }

    private void afterThresholdChange(ThresholdConfig cfg) {
        if (isEsp32HardwareConnected()) {
            thresholdsPushedAt = LocalDateTime.now();
            pushThresholdsToEsp32(cfg);
            esp32Bridge.fetchStatusJson().ifPresent(json -> syncFromEsp32(json, LocalDateTime.now()));
            return;
        }
        DeviceStatus device = getDeviceStatus();
        if ("AUTO".equalsIgnoreCase(device.getControlMode())) {
            applyAutoControl(getLatestReading(), cfg, getActuatorState(), device);
        }
    }

    private void pushThresholdsToEsp32(ThresholdConfig cfg) {
        esp32Bridge.sendThresholds(cfg.getTempLow(), cfg.getTempHigh(), cfg.getSoilDry(), cfg.getSoilWet(),
                cfg.getAirHumidityLow(), cfg.getAirHumidityHigh());
    }

    @Transactional
    public long markAllAlertsRead() {
        List<AlertEvent> unread = alertRepo.findByReadFalse();
        for (AlertEvent a : unread) {
            a.setRead(true);
        }
        alertRepo.saveAll(unread);
        return 0L;
    }

    @Transactional
    public DeviceStatus togglePushNotifications(boolean enabled) {
        DeviceStatus device = getDeviceStatus();
        device.setPushNotificationsEnabled(enabled);
        return deviceRepo.save(device);
    }

    @Transactional
    public DeviceStatus toggleSimulatedConnection() {
        DeviceStatus device = getDeviceStatus();
        device.setOnline(!device.isOnline());
        if (device.isOnline()) {
            device.setLastSeenAt(LocalDateTime.now());
            device.setLatestMessage("ESP32 đã kết nối lại mạng WiFi.");
        } else {
            device.setLatestMessage("Mất kết nối với thiết bị ESP32.");
        }
        device.setLatestMessageAt(LocalDateTime.now());
        return deviceRepo.save(device);
    }

    @Transactional
    public LeafDiagnosis simulateLeafCapture() {
        Object[][] samples = {
                {"Nhiễm nấm", 89, "Luống 3", "Ngắt bỏ lá bệnh, giảm độ ẩm, tăng thông gió; phun thuốc gốc đồng hoặc Mancozeb theo nhãn.", false},
                {"Sâu hại ăn lá", 78, "Luống 1", "Kiểm tra mặt dưới lá vào sáng sớm, sử dụng chế phẩm sinh học Bt hoặc dầu neem.", false},
                {"Đốm lá sớm (Early Blight)", 84, "Luống 2", "Tránh tưới ướt tán lá buổi tối, cắt tỉa lá già gần gốc và luân phiên thuốc trừ nấm.", false},
                {"Lá khỏe mạnh", 96, "Luống 4", "Lá cà chua xanh tốt, không phát hiện dấu hiệu sâu bệnh. Tiếp tục duy trì chế độ hiện tại.", true}
        };
        Object[] pick = samples[leafSampleIndex % samples.length];
        leafSampleIndex++;

        LeafDiagnosis diagnosis = leafRepo.save(new LeafDiagnosis(
                (String) pick[0],
                (int) pick[1],
                (String) pick[2],
                (String) pick[3],
                (boolean) pick[4],
                LocalDateTime.now()
        ));

        if (!diagnosis.isHealthy()) {
            alertRepo.save(new AlertEvent(
                    "LEAF_DISEASE",
                    "WARNING",
                    "Phát hiện bệnh lá: " + diagnosis.getDiseaseName() + " (" + diagnosis.getConfidence() + "%)",
                    "Camera tại " + diagnosis.getBedLocation() + ": " + diagnosis.getRecommendation(),
                    false,
                    LocalDateTime.now()
            ));
        }

        DeviceStatus device = getDeviceStatus();
        device.setLatestMessage("AI kiểm tra lá (" + diagnosis.getBedLocation() + "): " + diagnosis.getDiseaseName() + " · " + diagnosis.getConfidence() + "%.");
        device.setLatestMessageAt(LocalDateTime.now());
        deviceRepo.save(device);

        return diagnosis;
    }

    @Transactional
    public SensorReading ingestTelemetry(TelemetryRequestDto req) {
        LocalDateTime now = LocalDateTime.now();
        this.lastHardwareTelemetryAt = now;

        DeviceStatus device = getDeviceStatus();
        boolean wasOffline = !device.isOnline();
        device.setOnline(true);
        device.setLastSeenAt(now);
        if (req.wifiRssi() != null) device.setWifiRssi(req.wifiRssi());
        if (req.uptimeSeconds() != null) device.setUptimeSeconds(req.uptimeSeconds());
        if (req.ipAddress() != null && !req.ipAddress().isBlank()) device.setIpAddress(req.ipAddress());
        if (req.hostname() != null && !req.hostname().isBlank()) device.setHostname(req.hostname());
        if (req.firmwareVersion() != null && !req.firmwareVersion().isBlank()) device.setFirmwareVersion(req.firmwareVersion());
        if (wasOffline) {
            device.setLatestMessage("ESP32 thật đã kết nối và gửi dữ liệu cảm biến.");
            device.setLatestMessageAt(now);
        }
        deviceRepo.save(device);

        SensorReading reading = sensorRepo.save(new SensorReading(
                round1(req.temperature()),
                round1(req.airHumidity()),
                round1(req.soilMoisture()),
                now
        ));

        if ("AUTO".equalsIgnoreCase(device.getControlMode())) {
            applyAutoControl(reading, getThresholds(), getActuatorState(), device);
        }
        return reading;
    }

    @Transactional
    public LeafDiagnosis ingestLeafReport(LeafReportDto req) {
        LocalDateTime now = LocalDateTime.now();
        LeafDiagnosis diagnosis = leafRepo.save(new LeafDiagnosis(
                req.diseaseName(),
                Math.max(0, Math.min(100, req.confidence())),
                (req.bedLocation() == null || req.bedLocation().isBlank()) ? "Luống 1" : req.bedLocation(),
                req.recommendation() == null ? "" : req.recommendation(),
                req.healthy(),
                now
        ));

        if (!diagnosis.isHealthy()) {
            alertRepo.save(new AlertEvent(
                    "LEAF_DISEASE",
                    "WARNING",
                    "Phát hiện bệnh lá: " + diagnosis.getDiseaseName() + " (" + diagnosis.getConfidence() + "%)",
                    "Camera tại " + diagnosis.getBedLocation() + ": " + diagnosis.getRecommendation(),
                    false,
                    now
            ));
        }

        DeviceStatus device = getDeviceStatus();
        device.setLatestMessage("AI kiểm tra lá (" + diagnosis.getBedLocation() + "): " + diagnosis.getDiseaseName() + " · " + diagnosis.getConfidence() + "%.");
        device.setLatestMessageAt(now);
        deviceRepo.save(device);
        return diagnosis;
    }

    @Scheduled(fixedDelay = 2000)
    @Transactional
    public void pollEsp32Status() {
        var opt = esp32Bridge.fetchStatusJson();
        if (opt.isEmpty()) return;
        syncFromEsp32(opt.get(), LocalDateTime.now());
    }

    /**
     * ESP32 là nguồn sự thật: chế độ (nút trên tủ / Web / Mobile / Blynk), trạng thái 6 hệ thống,
     * thiết bị và ngưỡng. Web & Mobile chỉ hiển thị lại đúng những gì ESP32 đang chạy.
     */
    private synchronized void syncFromEsp32(String json, LocalDateTime now) {
        this.lastHardwareTelemetryAt = now;

        double temp = extractDouble(json, "temp", -1);
        double hum = extractDouble(json, "hum", -1);
        double soil = extractDouble(json, "soil", -1);
        int modeVal = (int) extractDouble(json, "mode", -1);

        SensorReading prev = getLatestReading();
        double finalTemp = temp >= 0 ? round1(temp) : prev.getTemperature();
        double finalHum = hum >= 0 ? round1(hum) : prev.getAirHumidity();
        // Cảm biến đất mất tín hiệu -> ESP32 gửi -1 -> lưu -1 = "Không xác định" (không giữ số cũ)
        double finalSoil = soil >= 0 ? round1(soil) : -1;
        SensorReading reading = sensorRepo.save(new SensorReading(finalTemp, finalHum, finalSoil, now));

        DeviceStatus dev = getDeviceStatus();
        dev.setOnline(true);
        dev.setLastSeenAt(now);
        dev.setIpAddress(esp32Bridge.getBaseUrl().replace("http://", "").replace("https://", ""));
        dev.setHostname("smartfarm-cachua.local");
        String fw = extractString(json, "fw");
        dev.setFirmwareVersion(fw != null && !fw.isBlank() ? fw : "ESP32-Blynk-Web");

        // --- Chế độ: đồng bộ 2 chiều ---
        if (modeVal == 0 || modeVal == 1) {
            String espMode = modeVal == 1 ? "AUTO" : "MANUAL";
            boolean waiting = pendingMode != null && pendingModeAt != null
                    && pendingModeAt.isAfter(now.minusSeconds(10));
            if (waiting && !pendingMode.equals(espMode)) {
                esp32Bridge.sendMode("AUTO".equals(pendingMode));   // gửi lại nếu ESP32 chưa nhận
            } else {
                pendingMode = null;
                dev.setControlMode(espMode);                          // nút nhấn trên tủ -> Web/Mobile đổi theo
            }
        }
        deviceRepo.save(dev);

        // --- Trạng thái hệ thống & thiết bị ---
        ActuatorState act = getActuatorState();
        boolean[] before = new boolean[SYSTEMS.length];
        for (int i = 0; i < SYSTEMS.length; i++) before[i] = getSys(act, i);
        String[] keys = {"sys_heat", "sys_cool", "sys_water", "sys_dry", "sys_mist", "sys_vent"};
        for (int i = 0; i < keys.length; i++) setSys(act, i, extractDouble(json, keys[i], 0) == 1);
        act.setLampOn(extractDouble(json, "DEN", 0) == 1);
        act.setFanOn(extractDouble(json, "QUAT", 0) == 1);
        act.setPumpOn(extractDouble(json, "BOM", 0) == 1);
        act.setMistOn(extractDouble(json, "PHUN", 0) == 1);
        act.setWindowOpen(extractDouble(json, "CUA", 0) == 1);
        act.setUpdatedAt(now);
        actuatorRepo.save(act);

        ThresholdConfig cfg = syncThresholdsFromEsp32(json, now);

        if ("AUTO".equals(dev.getControlMode())) {
            boolean[] after = new boolean[SYSTEMS.length];
            for (int i = 0; i < SYSTEMS.length; i++) after[i] = getSys(act, i);
            logAutoTransitions(before, after, reading, cfg, null);
        }

        String msg = extractString(json, "msg");
        if (msg != null && !msg.isBlank() && !msg.equals(dev.getLatestMessage())) {
            dev.setLatestMessage(msg);
            dev.setLatestMessageAt(now);
            deviceRepo.save(dev);
        }
    }

    /** Ngưỡng: Web/Mobile vừa đổi -> đẩy xuống ESP32; ngược lại ESP32 (Blynk/biến trở) đổi -> cập nhật Web/Mobile. */
    private ThresholdConfig syncThresholdsFromEsp32(String json, LocalDateTime now) {
        ThresholdConfig cfg = getThresholds();
        if (!json.contains("\"h_low\"")) {
            return cfg;   // firmware cũ chưa có ngưỡng độ ẩm không khí
        }
        double tl = extractDouble(json, "t_low", cfg.getTempLow());
        double th = extractDouble(json, "t_high", cfg.getTempHigh());
        double sl = extractDouble(json, "s_low", cfg.getSoilDry());
        double sh = extractDouble(json, "s_high", cfg.getSoilWet());
        double hl = extractDouble(json, "h_low", cfg.getAirHumidityLow());
        double hh = extractDouble(json, "h_high", cfg.getAirHumidityHigh());
        boolean same = Math.abs(tl - cfg.getTempLow()) < 0.05 && Math.abs(th - cfg.getTempHigh()) < 0.05
                && Math.abs(sl - cfg.getSoilDry()) < 0.5 && Math.abs(sh - cfg.getSoilWet()) < 0.5
                && Math.abs(hl - cfg.getAirHumidityLow()) < 0.5 && Math.abs(hh - cfg.getAirHumidityHigh()) < 0.5;
        if (same) {
            thresholdsPushedAt = null;
            return cfg;
        }
        if (thresholdsPushedAt != null && thresholdsPushedAt.isAfter(now.minusSeconds(15))) {
            pushThresholdsToEsp32(cfg);
            return cfg;
        }
        thresholdsPushedAt = null;
        cfg.setTempLow(tl);
        cfg.setTempHigh(th);
        cfg.setSoilDry(sl);
        cfg.setSoilWet(sh);
        cfg.setAirHumidityLow(hl);
        cfg.setAirHumidityHigh(hh);
        cfg.setUpdatedAt(now);
        return thresholdRepo.save(cfg);
    }

    private double extractDouble(String json, String key, double fallback) {
        String token = "\"" + key + "\":";
        int idx = json.indexOf(token);
        if (idx < 0) return fallback;
        int start = idx + token.length();
        while (start < json.length() && Character.isWhitespace(json.charAt(start))) start++;
        int end = start;
        while (end < json.length() && "0123456789.-".indexOf(json.charAt(end)) >= 0) end++;
        if (end == start) return fallback;
        try {
            return Double.parseDouble(json.substring(start, end));
        } catch (NumberFormatException e) {
            return fallback;
        }
    }

    private String extractString(String json, String key) {
        String token = "\"" + key + "\":\"";
        int idx = json.indexOf(token);
        if (idx < 0) return null;
        int start = idx + token.length();
        StringBuilder sb = new StringBuilder();
        for (int i = start; i < json.length(); i++) {
            char c = json.charAt(i);
            if (c == '\\' && i + 1 < json.length()) {
                sb.append(json.charAt(++i));
            } else if (c == '"') {
                return sb.toString();
            } else {
                sb.append(c);
            }
        }
        return null;
    }

    @Scheduled(fixedDelayString = "${smartfarm.simulator.interval-ms:5000}")
    @Transactional
    public void simulateEsp32Tick() {
        // Nếu ESP32 thật vừa gửi dữ liệu trong 20 giây gần nhất -> không chạy giả lập
        if (isEsp32HardwareConnected()) {
            return;
        }

        // Nếu đang ở chế độ ESP32 thật (tắt giả lập) -> kiểm tra timeout mất kết nối
        if (!simulatorEnabled) {
            DeviceStatus device = getDeviceStatus();
            if (device.isOnline()) {
                device.setOnline(false);
                device.setLatestMessage("Mất tín hiệu từ ESP32 quá 20 giây.");
                device.setLatestMessageAt(LocalDateTime.now());
                deviceRepo.save(device);
            }
            return;
        }

        DeviceStatus device = getDeviceStatus();
        if (!device.isOnline()) return;

        SensorReading prev = getLatestReading();
        ActuatorState act = getActuatorState();
        ThresholdConfig cfg = getThresholds();

        // Drift sensors gently according to active actuators
        double dTemp = (random.nextDouble() - 0.48) * 0.45;
        if (act.isCoolingOn()) dTemp -= 0.35;
        if (act.isHeatingOn()) dTemp += 0.45;

        double dHum = (random.nextDouble() - 0.50) * 1.1;
        if (act.isMistOn()) dHum += 0.9;
        if (act.isFanOn() && !act.isMistOn()) dHum -= 0.7;

        double dSoil = (random.nextDouble() - 0.52) * 0.9;
        if (act.isWateringOn()) dSoil += 1.6;
        if (act.isSoilDryingOn()) dSoil -= 1.2;

        double nextTemp = round1(clamp(prev.getTemperature() + dTemp, 12.0, 38.0));
        double nextHum = round1(clamp(prev.getAirHumidity() + dHum, 35.0, 96.0));
        double nextSoil = round1(clamp(prev.getSoilMoisture() + dSoil, 20.0, 96.0));

        SensorReading reading = sensorRepo.save(new SensorReading(nextTemp, nextHum, nextSoil, LocalDateTime.now()));

        device.setLastSeenAt(LocalDateTime.now());
        device.setUptimeSeconds(device.getUptimeSeconds() + 5);
        device.setWifiRssi(-55 - random.nextInt(8));
        deviceRepo.save(device);

        if ("AUTO".equalsIgnoreCase(device.getControlMode())) {
            applyAutoControl(reading, cfg, act, device);
        }
    }

    /** Khuyến nghị theo Bảng 2.1: [sưởi, làm mát, tưới, làm khô, phun sương, thông gió]. */
    private boolean[] recommend(SensorReading r, ThresholdConfig cfg) {
        boolean hot = r.getTemperature() > cfg.getTempHigh();
        boolean cold = r.getTemperature() < cfg.getTempLow();
        boolean soilKnown = r.getSoilMoisture() >= 0;   // -1 = không xác định
        boolean soilDry = soilKnown && r.getSoilMoisture() < cfg.getSoilDry();
        boolean soilWet = soilKnown && r.getSoilMoisture() > cfg.getSoilWet();
        boolean humLow = r.getAirHumidity() < cfg.getAirHumidityLow();
        boolean humHigh = r.getAirHumidity() > cfg.getAirHumidityHigh();
        return new boolean[]{
                cold && !hot,       // t < 18°C  -> Sưởi (Đèn)
                hot,                // t > 30°C  -> Làm mát (Quạt + Phun sương)
                soilDry && !soilWet,// đất < 55% -> Tưới (Bơm)
                soilWet,            // đất > 72% -> Làm khô (Quạt + Cửa sổ)
                humLow && !humHigh, // KK < 65%  -> Phun sương
                humHigh             // KK > 75%  -> Thông gió (Quạt + Cửa sổ)
        };
    }

    /** Chỉ dùng khi KHÔNG có ESP32 thật (giả lập): Backend tự điều khiển theo Bảng 2.1. */
    private void applyAutoControl(SensorReading r, ThresholdConfig cfg, ActuatorState act, DeviceStatus device) {
        boolean[] before = new boolean[SYSTEMS.length];
        for (int i = 0; i < SYSTEMS.length; i++) before[i] = getSys(act, i);
        boolean[] next = recommend(r, cfg);
        for (int i = 0; i < SYSTEMS.length; i++) setSys(act, i, next[i]);
        act.syncHardwareFlags();
        actuatorRepo.save(act);
        logAutoTransitions(before, next, r, cfg, device);
    }

    /** Ghi cảnh báo khi hệ thống Tự động bật/tắt (dùng chung cho ESP32 thật và giả lập). */
    private void logAutoTransitions(boolean[] b, boolean[] a, SensorReading r, ThresholdConfig cfg, DeviceStatus device) {
        LocalDateTime now = LocalDateTime.now();
        String latestMsg = null;
        String t = formatNum(r.getTemperature());
        String s = formatNum(r.getSoilMoisture());
        String h = formatNum(r.getAirHumidity());

        // Nhiệt độ
        if (a[1] && !b[1]) {
            latestMsg = "Nhiệt độ cao, cần bật hệ thống làm mát (" + t + "°C > " + formatNum(cfg.getTempHigh()) + "°C).";
            alert("CRITICAL", "Nhiệt độ cao, cần bật hệ thống làm mát",
                    "Nhiệt độ đạt " + t + " °C (ngưỡng " + formatNum(cfg.getTempHigh()) + " °C). Đã bật hệ thống làm mát (Quạt + Phun sương).", now);
        } else if (a[0] && !b[0]) {
            latestMsg = "Nhiệt độ thấp, cần bật hệ thống sưởi (" + t + "°C < " + formatNum(cfg.getTempLow()) + "°C).";
            alert("WARNING", "Nhiệt độ thấp, cần bật hệ thống sưởi",
                    "Nhiệt độ giảm còn " + t + " °C (ngưỡng " + formatNum(cfg.getTempLow()) + " °C). Đã bật hệ thống sưởi (Đèn sưởi).", now);
        } else if (!a[0] && !a[1] && (b[0] || b[1])) {
            latestMsg = "Nhiệt độ ổn định, đã tắt hệ thống làm mát và sưởi (" + t + "°C).";
            alert("INFO", "Nhiệt độ ổn định, cần tắt hệ thống làm mát và sưởi",
                    "Nhiệt độ " + t + " °C (trong khoảng " + formatNum(cfg.getTempLow()) + "–" + formatNum(cfg.getTempHigh()) + " °C). Đã tắt Quạt, Phun sương, Đèn.", now);
        }

        // Độ ẩm đất
        if (a[3] && !b[3]) {
            latestMsg = "Độ ẩm đất cao, cần bật hệ thống làm khô (" + s + "% > " + formatNum(cfg.getSoilWet()) + "%).";
            alert("WARNING", "Độ ẩm đất cao, cần bật hệ thống làm khô",
                    "Độ ẩm đất đạt " + s + "% (ngưỡng " + formatNum(cfg.getSoilWet()) + "%). Đã bật hệ thống làm khô (Quạt + Cửa sổ thông gió).", now);
        } else if (a[2] && !b[2]) {
            latestMsg = "Độ ẩm đất thấp, cần bật hệ thống tưới (" + s + "% < " + formatNum(cfg.getSoilDry()) + "%).";
            alert("WARNING", "Độ ẩm đất thấp, cần bật hệ thống tưới",
                    "Độ ẩm đất giảm còn " + s + "% (ngưỡng " + formatNum(cfg.getSoilDry()) + "%). Đã bật hệ thống tưới (Máy bơm).", now);
        } else if (!a[2] && !a[3] && (b[2] || b[3])) {
            latestMsg = "Độ ẩm đất ổn định, đã tắt hệ thống tưới và làm khô (" + s + "%).";
            alert("INFO", "Độ ẩm đất ổn định, cần tắt hệ thống tưới và làm khô",
                    "Độ ẩm đất " + s + "% (trong khoảng " + formatNum(cfg.getSoilDry()) + "–" + formatNum(cfg.getSoilWet()) + "%). Đã tắt Máy bơm, Quạt, Cửa sổ.", now);
        }

        // Độ ẩm không khí (Bảng 2.1)
        if (a[5] && !b[5]) {
            latestMsg = "Độ ẩm không khí cao – cần bật hệ thống giảm ẩm (" + h + "% > " + formatNum(cfg.getAirHumidityHigh()) + "%).";
            alert("WARNING", "Độ ẩm không khí cao – cần bật hệ thống giảm ẩm",
                    "Độ ẩm không khí đạt " + h + "% (ngưỡng " + formatNum(cfg.getAirHumidityHigh()) + "%). Đã bật thông gió (Quạt + Cửa sổ thông gió).", now);
        } else if (a[4] && !b[4]) {
            latestMsg = "Độ ẩm không khí thấp – cần bật hệ thống tạo ẩm (" + h + "% < " + formatNum(cfg.getAirHumidityLow()) + "%).";
            alert("WARNING", "Độ ẩm không khí thấp – cần bật hệ thống tạo ẩm",
                    "Độ ẩm không khí giảm còn " + h + "% (ngưỡng " + formatNum(cfg.getAirHumidityLow()) + "%). Đã bật Phun sương.", now);
        } else if (!a[4] && !a[5] && (b[4] || b[5])) {
            latestMsg = "Độ ẩm không khí ổn định, đã tắt phun sương và thông gió (" + h + "%).";
            alert("INFO", "Độ ẩm không khí ổn định, cần tắt phun sương và thông gió",
                    "Độ ẩm không khí " + h + "% (trong khoảng " + formatNum(cfg.getAirHumidityLow()) + "–" + formatNum(cfg.getAirHumidityHigh()) + "%). Đã tắt Phun sương, Quạt, Cửa sổ.", now);
        }

        if (latestMsg != null && device != null) {
            device.setLatestMessage(latestMsg);
            device.setLatestMessageAt(now);
            deviceRepo.save(device);
        }
    }

    private void alert(String level, String title, String detail, LocalDateTime now) {
        alertRepo.save(new AlertEvent("THRESHOLD", level, title, detail, false, now));
    }

    /** Cảnh báo thao tác Thủ công ngược khuyến nghị — cùng nội dung với firmware ESP32 (wrongActionText). */
    private String checkWrongAction(String system, boolean on, SensorReading r, ThresholdConfig cfg) {
        int idx = systemIndex(system);
        if (idx < 0) return null;
        boolean[] rec = recommend(r, cfg);
        String t = formatNum(r.getTemperature());
        String s = formatNum(r.getSoilMoisture());
        String h = formatNum(r.getAirHumidity());
        boolean hot = r.getTemperature() > cfg.getTempHigh(), cold = r.getTemperature() < cfg.getTempLow();
        boolean soilKnown = r.getSoilMoisture() >= 0;
        boolean wet = soilKnown && r.getSoilMoisture() > cfg.getSoilWet(), dry = soilKnown && r.getSoilMoisture() < cfg.getSoilDry();
        if (on && !soilKnown && (idx == 2 || idx == 3)) {
            return "Cảm biến độ ẩm đất đang KHÔNG XÁC ĐỊNH (mất tín hiệu). Bạn có chắc muốn bật " + systemLabel(system) + "?";
        }
        boolean humHigh = r.getAirHumidity() > cfg.getAirHumidityHigh(), humLow = r.getAirHumidity() < cfg.getAirHumidityLow();
        boolean harm = on && switch (idx) {
            case 0 -> hot; case 1 -> cold; case 2 -> wet; case 3 -> dry; case 4 -> humHigh; case 5 -> humLow;
            default -> false;
        };
        if (rec[idx] == on && !harm) return null;

        if (!on) {
            return switch (idx) {
                case 0 -> "Nhiệt độ đang thấp (" + t + "°C). Bạn có chắc muốn tắt hệ thống sưởi?";
                case 1 -> "Nhiệt độ đang cao (" + t + "°C). Bạn có chắc muốn tắt hệ thống làm mát?";
                case 2 -> "Độ ẩm đất đang thấp (" + s + "%). Bạn có chắc muốn tắt hệ thống tưới?";
                case 3 -> "Độ ẩm đất đang cao (" + s + "%). Bạn có chắc muốn tắt hệ thống làm khô?";
                case 4 -> "Độ ẩm không khí đang thấp (" + h + "%) – cần bật hệ thống tạo ẩm. Bạn có chắc muốn tắt phun sương?";
                default -> "Độ ẩm không khí đang cao (" + h + "%) – cần bật hệ thống giảm ẩm. Bạn có chắc muốn tắt thông gió?";
            };
        }
        if (idx == 0 && hot) return "Không khuyến nghị bật sưởi vì nhiệt độ đang cao (" + t + "°C).";
        if (idx == 1 && cold) return "Không khuyến nghị bật làm mát vì nhiệt độ đang thấp (" + t + "°C).";
        if (idx == 2 && wet) return "Không khuyến nghị bật tưới vì đất đã ướt (" + s + "%).";
        if (idx == 3 && dry) return "Không khuyến nghị làm khô đất vì đất đang khô (" + s + "%).";
        if (idx == 4 && humHigh) return "Độ ẩm không khí đang cao (" + h + "%) – cần bật hệ thống giảm ẩm. Bật phun sương sẽ ẩm thêm, dễ sinh nấm bệnh.";
        if (idx == 5 && humLow) return "Độ ẩm không khí đang thấp (" + h + "%) – cần bật hệ thống tạo ẩm. Thông gió sẽ làm khô thêm.";
        return switch (idx) {
            case 0, 1 -> "Nhiệt độ đang ổn định (" + t + "°C). Bạn có chắc muốn bật " + systemLabel(system) + "?";
            case 2, 3 -> "Độ ẩm đất đang ổn định (" + s + "%). Bạn có chắc muốn bật " + systemLabel(system) + "?";
            default -> "Độ ẩm không khí đang ổn định (" + h + "%), không cần phun sương/thông gió. Bạn có chắc muốn bật " + systemLabel(system) + "?";
        };
    }

    private String systemLabel(String system) {
        return switch (system) {
            case "heating" -> "Làm ấm (Đèn sưởi)";
            case "cooling" -> "Làm mát (Quạt + phun sương)";
            case "watering" -> "Tưới (Bơm nước)";
            case "soilDrying" -> "Làm khô đất (Quạt + Cửa sổ thông gió)";
            case "humidifying" -> "Tạo ẩm (Phun sương)";
            case "ventilating" -> "Thông gió giảm ẩm (Quạt + Cửa sổ)";
            default -> system;
        };
    }

    private double clamp(double v, double min, double max) {
        return Math.max(min, Math.min(max, v));
    }

    private double round1(double v) {
        return Math.round(v * 10.0) / 10.0;
    }

    private String formatNum(double v) {
        return String.format("%.1f", v).replace('.', ',');
    }
}
