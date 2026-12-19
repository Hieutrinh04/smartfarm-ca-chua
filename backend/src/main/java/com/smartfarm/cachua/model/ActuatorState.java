package com.smartfarm.cachua.model;

import jakarta.persistence.*;
import java.time.LocalDateTime;

@Entity
@Table(name = "actuator_state")
public class ActuatorState {

    @Id
    @GeneratedValue(strategy = GenerationType.IDENTITY)
    private Long id;

    @Column(name = "heating_on", nullable = false)
    private boolean heatingOn = false;

    @Column(name = "cooling_on", nullable = false)
    private boolean coolingOn = false;

    @Column(name = "watering_on", nullable = false)
    private boolean wateringOn = false;

    @Column(name = "soil_drying_on", nullable = false)
    private boolean soilDryingOn = false;

    // Bảng 2.1 — Độ ẩm không khí: h < 65% -> Phun sương (tạo ẩm); h > 75% -> Thông gió (Quạt + Cửa sổ)
    @Column(name = "humidifying_on", nullable = false, columnDefinition = "boolean not null default false")
    private boolean humidifyingOn = false;

    @Column(name = "ventilating_on", nullable = false, columnDefinition = "boolean not null default false")
    private boolean ventilatingOn = false;

    @Column(name = "lamp_on", nullable = false)
    private boolean lampOn = false;

    @Column(name = "fan_on", nullable = false)
    private boolean fanOn = false;

    @Column(name = "pump_on", nullable = false)
    private boolean pumpOn = false;

    @Column(name = "mist_on", nullable = false)
    private boolean mistOn = false;

    @Column(name = "window_open", nullable = false, columnDefinition = "boolean not null default false")
    private boolean windowOpen = false;

    @Column(name = "updated_at", nullable = false)
    private LocalDateTime updatedAt = LocalDateTime.now();

    public void syncHardwareFlags() {
        // Giống applyDevices() trên ESP32
        this.lampOn = this.heatingOn;
        this.fanOn = this.coolingOn || this.soilDryingOn || this.ventilatingOn;
        this.pumpOn = this.wateringOn;
        this.mistOn = this.humidifyingOn || this.coolingOn;   // Bảng 2.1: làm mát = Quạt + Phun sương
        this.windowOpen = this.soilDryingOn || this.ventilatingOn;
        this.updatedAt = LocalDateTime.now();
    }

    public void turnOffAll() {
        this.heatingOn = false;
        this.coolingOn = false;
        this.wateringOn = false;
        this.soilDryingOn = false;
        this.humidifyingOn = false;
        this.ventilatingOn = false;
        syncHardwareFlags();
    }

    public Long getId() { return id; }
    public void setId(Long id) { this.id = id; }

    public boolean isHeatingOn() { return heatingOn; }
    public void setHeatingOn(boolean heatingOn) { this.heatingOn = heatingOn; }

    public boolean isCoolingOn() { return coolingOn; }
    public void setCoolingOn(boolean coolingOn) { this.coolingOn = coolingOn; }

    public boolean isWateringOn() { return wateringOn; }
    public void setWateringOn(boolean wateringOn) { this.wateringOn = wateringOn; }

    public boolean isSoilDryingOn() { return soilDryingOn; }
    public void setSoilDryingOn(boolean soilDryingOn) { this.soilDryingOn = soilDryingOn; }

    public boolean isHumidifyingOn() { return humidifyingOn; }
    public void setHumidifyingOn(boolean humidifyingOn) { this.humidifyingOn = humidifyingOn; }
    public boolean isVentilatingOn() { return ventilatingOn; }
    public void setVentilatingOn(boolean ventilatingOn) { this.ventilatingOn = ventilatingOn; }
    public boolean isLampOn() { return lampOn; }
    public void setLampOn(boolean lampOn) { this.lampOn = lampOn; }

    public boolean isFanOn() { return fanOn; }
    public void setFanOn(boolean fanOn) { this.fanOn = fanOn; }

    public boolean isPumpOn() { return pumpOn; }
    public void setPumpOn(boolean pumpOn) { this.pumpOn = pumpOn; }

    public boolean isMistOn() { return mistOn; }
    public void setMistOn(boolean mistOn) { this.mistOn = mistOn; }

    public boolean isWindowOpen() { return windowOpen; }
    public void setWindowOpen(boolean windowOpen) { this.windowOpen = windowOpen; }

    public LocalDateTime getUpdatedAt() { return updatedAt; }
    public void setUpdatedAt(LocalDateTime updatedAt) { this.updatedAt = updatedAt; }
}
