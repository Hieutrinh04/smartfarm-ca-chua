package com.smartfarm.cachua.model;

import jakarta.persistence.*;
import java.time.LocalDateTime;

@Entity
@Table(name = "raspberry_pi_status")
public class RaspberryPiStatus {

    @Id
    @GeneratedValue(strategy = GenerationType.IDENTITY)
    private Long id;

    @Column(name = "device_name", nullable = false, length = 120)
    private String deviceName = "Raspberry Pi Camera AI";

    @Column(nullable = false, length = 120)
    private String hostname = "raspberrypi.local";

    @Column(name = "ip_address", nullable = false, length = 45)
    private String ipAddress = "192.168.1.60";

    @Column(name = "stream_url", nullable = false, length = 255)
    private String streamUrl = "http://192.168.1.60:5000/video_feed";

    @Column(name = "cpu_temp", nullable = false)
    private double cpuTemp = 0.0;

    @Column(name = "cpu_usage", nullable = false)
    private double cpuUsage = 0.0;

    @Column(name = "memory_usage", nullable = false)
    private double memoryUsage = 0.0;

    @Column(name = "uptime_seconds", nullable = false)
    private long uptimeSeconds = 0L;

    @Column(nullable = false)
    private boolean online = false;

    @Column(name = "camera_ready", nullable = false)
    private boolean cameraReady = false;

    @Column(name = "ai_model", nullable = false, length = 120)
    private String aiModel = "TomatoLeaf-Vision v1.0";

    @Column(name = "capture_requested", nullable = false)
    private boolean captureRequested = false;

    @Column(name = "last_seen_at")
    private LocalDateTime lastSeenAt;

    @Column(name = "latest_note", length = 255)
    private String latestNote = "Chưa có tín hiệu từ Raspberry Pi. Chạy pi_agent.py để kết nối.";

    public Long getId() { return id; }
    public void setId(Long id) { this.id = id; }

    public String getDeviceName() { return deviceName; }
    public void setDeviceName(String deviceName) { this.deviceName = deviceName; }

    public String getHostname() { return hostname; }
    public void setHostname(String hostname) { this.hostname = hostname; }

    public String getIpAddress() { return ipAddress; }
    public void setIpAddress(String ipAddress) { this.ipAddress = ipAddress; }

    public String getStreamUrl() { return streamUrl; }
    public void setStreamUrl(String streamUrl) { this.streamUrl = streamUrl; }

    public double getCpuTemp() { return cpuTemp; }
    public void setCpuTemp(double cpuTemp) { this.cpuTemp = cpuTemp; }

    public double getCpuUsage() { return cpuUsage; }
    public void setCpuUsage(double cpuUsage) { this.cpuUsage = cpuUsage; }

    public double getMemoryUsage() { return memoryUsage; }
    public void setMemoryUsage(double memoryUsage) { this.memoryUsage = memoryUsage; }

    public long getUptimeSeconds() { return uptimeSeconds; }
    public void setUptimeSeconds(long uptimeSeconds) { this.uptimeSeconds = uptimeSeconds; }

    public boolean isOnline() { return online; }
    public void setOnline(boolean online) { this.online = online; }

    public boolean isCameraReady() { return cameraReady; }
    public void setCameraReady(boolean cameraReady) { this.cameraReady = cameraReady; }

    public String getAiModel() { return aiModel; }
    public void setAiModel(String aiModel) { this.aiModel = aiModel; }

    public boolean isCaptureRequested() { return captureRequested; }
    public void setCaptureRequested(boolean captureRequested) { this.captureRequested = captureRequested; }

    public LocalDateTime getLastSeenAt() { return lastSeenAt; }
    public void setLastSeenAt(LocalDateTime lastSeenAt) { this.lastSeenAt = lastSeenAt; }

    public String getLatestNote() { return latestNote; }
    public void setLatestNote(String latestNote) { this.latestNote = latestNote; }
}
