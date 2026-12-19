package com.smartfarm.cachua.controller;

import com.smartfarm.cachua.dto.*;
import com.smartfarm.cachua.model.*;
import com.smartfarm.cachua.service.SmartFarmService;
import org.springframework.web.bind.annotation.*;

import java.util.List;
import java.util.Map;

@RestController
@RequestMapping("/api/v1")
public class ApiController {

    private final SmartFarmService service;

    public ApiController(SmartFarmService service) {
        this.service = service;
    }

    @GetMapping("/dashboard")
    public DashboardSnapshotDto getDashboard() {
        return service.getSnapshot();
    }

    @GetMapping("/charts")
    public List<SensorReading> getCharts(@RequestParam(defaultValue = "live") String range) {
        return service.getChartHistory(range);
    }

    @GetMapping("/alerts")
    public List<AlertEvent> getAlerts(@RequestParam(defaultValue = "ALL") String category) {
        return service.getAlerts(category);
    }

    @PostMapping("/alerts/read-all")
    public Map<String, Object> markAllAlertsRead() {
        long unread = service.markAllAlertsRead();
        return Map.of("unreadAlerts", unread);
    }

    @PostMapping("/mode")
    public DeviceStatus setMode(@RequestBody Map<String, String> body) {
        return service.setControlMode(body.getOrDefault("mode", "AUTO"));
    }

    @PostMapping("/control")
    public ControlResponseDto controlSystem(@RequestBody ControlCommandDto cmd) {
        return service.controlSystem(cmd);
    }

    @PostMapping("/control/stop-all")
    public ActuatorState stopAll() {
        return service.emergencyStopAll();
    }

    @PutMapping("/thresholds")
    public ThresholdConfig updateThresholds(@RequestBody ThresholdUpdateDto dto) {
        return service.updateThresholds(dto);
    }

    @PostMapping("/thresholds/reset")
    public ThresholdConfig resetThresholds() {
        return service.resetThresholds();
    }

    @PostMapping("/settings/notifications")
    public DeviceStatus toggleNotifications(@RequestBody Map<String, Boolean> body) {
        return service.togglePushNotifications(Boolean.TRUE.equals(body.get("enabled")));
    }

    @PostMapping("/demo/capture-leaf")
    public LeafDiagnosis captureLeaf() {
        return service.simulateLeafCapture();
    }

    @PostMapping("/demo/toggle-connection")
    public DeviceStatus toggleConnection() {
        return service.toggleSimulatedConnection();
    }

    @PostMapping("/settings/simulator")
    public Map<String, Object> toggleSimulator(@RequestBody Map<String, Boolean> body) {
        boolean enabled = service.setSimulatorEnabled(Boolean.TRUE.equals(body.get("enabled")));
        return Map.of(
                "simulatorEnabled", enabled,
                "esp32HardwareConnected", service.isEsp32HardwareConnected()
        );
    }

    // Endpoint dành cho phần cứng ESP32 thật gửi dữ liệu cảm biến định kỳ (5s/lần)
    @PostMapping("/esp32/telemetry")
    public Map<String, Object> ingestEsp32Telemetry(@RequestBody TelemetryRequestDto req) {
        SensorReading saved = service.ingestTelemetry(req);
        return Map.of(
                "reading", saved,
                "actuators", service.getActuatorState(),
                "thresholds", service.getThresholds(),
                "mode", service.getDeviceStatus().getControlMode()
        );
    }

    // Endpoint cho ESP32 poll nhanh lệnh bật/tắt relay (1-2s/lần) khi người dùng bấm trên Web/App
    @GetMapping("/esp32/commands")
    public Map<String, Object> getEsp32Commands() {
        return Map.of(
                "actuators", service.getActuatorState(),
                "thresholds", service.getThresholds(),
                "mode", service.getDeviceStatus().getControlMode()
        );
    }

    // Endpoint cho ESP32-CAM hoặc AI service gửi kết quả nhận diện bệnh lá thật
    @PostMapping("/esp32/leaf")
    public LeafDiagnosis reportLeafDiagnosis(@RequestBody LeafReportDto req) {
        return service.ingestLeafReport(req);
    }

    // ==================== RASPBERRY PI ENDPOINTS ====================

    @GetMapping("/raspberry/status")
    public Map<String, Object> getRaspberryStatus() {
        return Map.of(
                "raspberryPi", service.getRaspberryPiStatus(),
                "connected", service.isRaspberryPiConnected()
        );
    }

    @PostMapping("/raspberry/heartbeat")
    public Map<String, Object> ingestRaspberryHeartbeat(@RequestBody RaspberryHeartbeatDto req) {
        return service.ingestRaspberryHeartbeat(req);
    }

    @PutMapping("/raspberry/config")
    public RaspberryPiStatus updateRaspberryConfig(@RequestBody RaspberryConfigDto dto) {
        return service.updateRaspberryConfig(dto);
    }

    @PostMapping("/raspberry/capture")
    public Map<String, Object> requestRaspberryCapture() {
        return service.requestRaspberryCapture();
    }

    @PostMapping("/raspberry/leaf")
    public LeafDiagnosis reportRaspberryLeaf(@RequestBody LeafReportDto req) {
        return service.ingestRaspberryLeafReport(req);
    }
}
