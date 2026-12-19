package com.smartfarm.cachua.model;

import java.time.LocalDateTime;

import jakarta.persistence.Column;
import jakarta.persistence.Entity;
import jakarta.persistence.GeneratedValue;
import jakarta.persistence.GenerationType;
import jakarta.persistence.Id;
import jakarta.persistence.Table;

@Entity
@Table(name = "device_status")
public class DeviceStatus {

    @Id
    @GeneratedValue(strategy = GenerationType.IDENTITY)
    private Long id;

    @Column(name = "greenhouse_name", nullable = false, length = 120)
    private String greenhouseName = "Nhà kính số 1";

    @Column(nullable = false, length = 120)
    private String hostname = "smartfarm-cachua.local";

    @Column(name = "ip_address", nullable = false, length = 45)
    private String ipAddress = "192.168.1.50";

    @Column(name = "wifi_rssi", nullable = false)
    private Integer wifiRssi = -58;

    @Column(name = "uptime_seconds", nullable = false)
    private Long uptimeSeconds = 277200L; // 3 ngày 5 giờ

    @Column(name = "firmware_version", nullable = false, length = 32)
    private String firmwareVersion = "v2.1";

    @Column(nullable = false)
    private boolean online = true;

    @Column(name = "control_mode", nullable = false, length = 16)
    private String controlMode = "AUTO"; // AUTO | MANUAL

    @Column(name = "push_notifications_enabled", nullable = false)
    private boolean pushNotificationsEnabled = true;

    @Column(name = "last_seen_at", nullable = false)
    private LocalDateTime lastSeenAt = LocalDateTime.now();

    @Column(name = "latest_message", length = 255)
    private String latestMessage = "Tự động tắt hệ thống làm khô đất.";

    @Column(name = "latest_message_at", nullable = false)
    private LocalDateTime latestMessageAt = LocalDateTime.now();

    public Long getId() { return id; }
    public void setId(Long id) { this.id = id; }

    public String getGreenhouseName() { return greenhouseName; }
    public void setGreenhouseName(String greenhouseName) { this.greenhouseName = greenhouseName; }

    public String getHostname() { return hostname; }
    public void setHostname(String hostname) { this.hostname = hostname; }

    public String getIpAddress() { return ipAddress; }
    public void setIpAddress(String ipAddress) { this.ipAddress = ipAddress; }

    public Integer getWifiRssi() { return wifiRssi; }
    public void setWifiRssi(Integer wifiRssi) { this.wifiRssi = wifiRssi; }

    public Long getUptimeSeconds() { return uptimeSeconds; }
    public void setUptimeSeconds(Long uptimeSeconds) { this.uptimeSeconds = uptimeSeconds; }

    public String getFirmwareVersion() { return firmwareVersion; }
    public void setFirmwareVersion(String firmwareVersion) { this.firmwareVersion = firmwareVersion; }

    public boolean isOnline() { return online; }
    public void setOnline(boolean online) { this.online = online; }

    public String getControlMode() { return controlMode; }
    public void setControlMode(String controlMode) { this.controlMode = controlMode; }

    public boolean isPushNotificationsEnabled() { return pushNotificationsEnabled; }
    public void setPushNotificationsEnabled(boolean pushNotificationsEnabled) { this.pushNotificationsEnabled = pushNotificationsEnabled; }

    public LocalDateTime getLastSeenAt() { return lastSeenAt; }
    public void setLastSeenAt(LocalDateTime lastSeenAt) { this.lastSeenAt = lastSeenAt; }

    public String getLatestMessage() { return latestMessage; }
    public void setLatestMessage(String latestMessage) { this.latestMessage = latestMessage; }

    public LocalDateTime getLatestMessageAt() { return latestMessageAt; }
    public void setLatestMessageAt(LocalDateTime latestMessageAt) { this.latestMessageAt = latestMessageAt; }
}
